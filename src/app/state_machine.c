#include <stdbool.h>

#include "state_machine.h"
#include "power_input.h"
#include "temp_sensor.h"
#include "pump.h"
#include "fan.h"
#include "watchdog.h"
#include "scheduler.h"
#include "timer.h"
#include "logger.h"
#include "config.h"
#include "pi_controller.h"
#include "cooling_control.h"
#include "can_bus.h"

/* ========================================================= */
/* Local types                                               */
/* ========================================================= */

typedef struct
{
    AppState current_state;
    int valid_power_count;

    int cooling_demand;
    int ambient_temperature_c;
    int fault_active;
    int pump_command;
    int fan_command;
} RuntimeData;

typedef struct
{
    float init_temp_c;
    float target_temp_c;
    float kp;
    float ki;
    float kd;
} TestConfig;

typedef struct
{
    float model_temp_c;
    float c_th;
    float k_pass;
    float k_cool;
    float power_loss;
} PlantModel;

typedef struct
{
    int complete;
    int pass;
    unsigned long settle_start_ms;
    unsigned long settle_time_ms;
} TestResult;

/* ========================================================= */
/* File-scope data                                           */
/* ========================================================= */

static RuntimeData runtime_data =
{
    .current_state = IDLE,
    .valid_power_count = 0,
    .cooling_demand = 0,
    .ambient_temperature_c = AMBIENT_TEMPERATURE_C,
    .fault_active = 0,
    .pump_command = 0,
    .fan_command = 0
};

static TestConfig test_config =
{
    .init_temp_c = AMBIENT_TEMPERATURE_C,
    .target_temp_c = TARGET_TEMPERATURE_C,
    .kp = PI_KP_DEFAULT,
    .ki = PI_KI_DEFAULT,
    .kd = 0.0f   /* currently unused */
};

static PlantModel plant_model =
{
    .model_temp_c = AMBIENT_TEMPERATURE_C,
    .c_th = THERMAL_CAPACITANCE_DEFAULT,
    .k_pass = PASSIVE_COOLING_GAIN_DEFAULT,
    .k_cool = ACTIVE_COOLING_GAIN_DEFAULT,
    .power_loss = POWER_LOSS_DEFAULT
};

static TestResult test_result =
{
    .complete = 0,
    .pass = 0,
    .settle_start_ms = 0UL,
    .settle_time_ms = 0UL
};

static PIController pi_controller;
static CoolingControlConfig cooling_config;

/* ========================================================= */
/* Local helper functions                                    */
/* ========================================================= */

static void RunControlTask50ms(void);
static void RunLoggingTask100ms(void);
static void RunServiceTask250ms(void);

static void ResetRuntimeData(void);
static void ResetTestResult(void);
static void ApplyOutputs(void);
static void UpdateSensorFromModel(void);
static void ForceMaxCooling(void);
static float AbsFloat(float value);

static int ReceiveTemperatureFromCan(int *temperature_c);
static int ReceivePumpCommandFromCan(int *pump_cmd);
static int ReceiveFanCommandFromCan(int *fan_cmd);

/* ========================================================= */
/* Public API                                                */
/* ========================================================= */

//*************************************************************************************************
//  ConfigureClosedLoopTest()
//*************************************************************************************************
//! @brief                          Configure closed-loop test inputs
//! @details                        Stores test temperatures and controller gains used
//!                                 by the state machine.
//!
//! @param[in]  init_temp_c:        initial temperature value
//! @param[in]  target_temp_c:      target temperature value
//! @param[in]  kp:                 proportional gain
//! @param[in]  ki:                 integral gain
//! @param[in]  kd:                 derivative gain (currently unused)
//!
//*************************************************************************************************
void ConfigureClosedLoopTest(float init_temp_c,
                             float target_temp_c,
                             float kp,
                             float ki,
                             float kd)
{
    if (init_temp_c < (float)AMBIENT_TEMPERATURE_C)
    {
        init_temp_c = (float)AMBIENT_TEMPERATURE_C;
    }

    if (target_temp_c < (float)AMBIENT_TEMPERATURE_C)
    {
        target_temp_c = (float)AMBIENT_TEMPERATURE_C;
    }

    test_config.init_temp_c = init_temp_c;
    test_config.target_temp_c = target_temp_c;
    test_config.kp = kp;
    test_config.ki = ki;
    test_config.kd = kd;
}

//*************************************************************************************************
//  IsTestComplete()
//*************************************************************************************************
//! @brief               Check whether test is complete
//! @details
//!
//! @return              return test completion state
//*************************************************************************************************
int IsTestComplete(void)
{
    return test_result.complete;
}

//*************************************************************************************************
//  DidTestPass()
//*************************************************************************************************
//! @brief               Check whether test passed
//! @details
//!
//! @return              return test pass state
//*************************************************************************************************
int DidTestPass(void)
{
    return test_result.pass;
}

//*************************************************************************************************
//  GetTestSettleTimeMs()
//*************************************************************************************************
//! @brief               Get test settle time
//! @details
//!
//! @return              return settle time in milliseconds
//*************************************************************************************************
unsigned long GetTestSettleTimeMs(void)
{
    return test_result.settle_time_ms;
}

//*************************************************************************************************
//  GetCoolingDemand()
//*************************************************************************************************
//! @brief               Get current cooling demand
//! @details
//!
//! @return              return current cooling demand
//*************************************************************************************************
int GetCoolingDemand(void)
{
    return runtime_data.cooling_demand;
}

//*************************************************************************************************
//  GetModelTemperatureC()
//*************************************************************************************************
//! @brief               Get current model temperature
//! @details
//!
//! @return              return current model temperature in degree C
//*************************************************************************************************
float GetModelTemperatureC(void)
{
    return plant_model.model_temp_c;
}

//*************************************************************************************************
//  SetState()
//*************************************************************************************************
//! @brief                   Set current application state
//! @details
//!
//! @param[in]  new_state:   new application state
//!
//*************************************************************************************************
void SetState(AppState new_state)
{
    runtime_data.current_state = new_state;
}

//*************************************************************************************************
//  GetState()
//*************************************************************************************************
//! @brief               Get current application state
//! @details
//!
//! @return              return current application state
//*************************************************************************************************
AppState GetState(void)
{
    return runtime_data.current_state;
}

//*************************************************************************************************
//  StateMachineStep()
//*************************************************************************************************
//! @brief               Execute one state-machine step
//! @details             Runs the current state handler.
//!
//*************************************************************************************************
void StateMachineStep(void)
{
    switch (runtime_data.current_state)
    {
        case IDLE:
            IdleState();
            break;

        case INIT:
            InitState();
            break;

        case RUN:
            RunState();
            break;

        case ERROR_STATE:
            ErrorState();
            break;

        case RESET:
            ResetState();
            break;

        default:
            runtime_data.current_state = ERROR_STATE;
            break;
    }
}

/* ========================================================= */
/* States                                                    */
/* ========================================================= */

//*************************************************************************************************
//  IdleState()
//*************************************************************************************************
//! @brief               Execute IDLE state
//! @details             Waits for stable power input before transitioning to INIT.
//!
//*************************************************************************************************
void IdleState(void)
{
    if (!IsServiceTimer250msExpired())
    {
        return;
    }

    ClearServiceTimer250msFlag();

    if (IsPowerInputEnabled())
    {
        runtime_data.valid_power_count++;
    }
    else
    {
        runtime_data.valid_power_count = 0;
    }

    if (runtime_data.valid_power_count >= MIN_VALID_POWER_COUNTS)
    {
        runtime_data.valid_power_count = 0;
        SetState(INIT);
    }
}

//*************************************************************************************************
//  InitState()
//*************************************************************************************************
//! @brief               Execute INIT state
//! @details             Initializes runtime data, actuator modules, watchdog,
//!                      controller configuration, and minimum outputs.
//!
//*************************************************************************************************
void InitState(void)
{
    bool valid_state = true;

    ResetRuntimeData();
    ResetTestResult();

    plant_model.model_temp_c = test_config.init_temp_c;

    if (!FanInit())
    {
        valid_state = false;
    }

    if (!PumpInit())
    {
        valid_state = false;
    }

    InitWatchdog();
    SchedulerClearAllFlags();

    CoolingControl_InitDefaultConfig(&cooling_config);

    if (!PIController_Init(&pi_controller,
                           test_config.kp,
                           test_config.ki,
                           CONTROL_PERIOD_SEC,
                           CONTROL_OUTPUT_MIN,
                           CONTROL_OUTPUT_MAX,
                           0.0f))
    {
        valid_state = false;
    }

    CoolingControl_SetMinOutputs(&cooling_config,
                                 &runtime_data.pump_command,
                                 &runtime_data.fan_command);

    ApplyOutputs();
    UpdateSensorFromModel();

    SetState(valid_state ? RUN : ERROR_STATE);
}

//*************************************************************************************************
//  RunState()
//*************************************************************************************************
//! @brief               Execute RUN state
//! @details             Runs periodic control, logging, and service tasks.
//!
//*************************************************************************************************
void RunState(void)
{
    if (IsControlTimer50msExpired())
    {
        ClearControlTimer50msFlag();
        RunControlTask50ms();
    }

    if (IsLoggingTimer100msExpired())
    {
        ClearLoggingTimer100msFlag();
        RunLoggingTask100ms();
    }

    if (IsServiceTimer250msExpired())
    {
        ClearServiceTimer250msFlag();
        RunServiceTask250ms();
    }
}

//*************************************************************************************************
//  ErrorState()
//*************************************************************************************************
//! @brief               Execute ERROR_STATE
//! @details             Forces maximum cooling and marks the test as failed.
//!
//*************************************************************************************************
void ErrorState(void)
{
    ForceMaxCooling();
    runtime_data.fault_active = 1;

    test_result.complete = 1;
    test_result.pass = 0;
}

//*************************************************************************************************
//  ResetState()
//*************************************************************************************************
//! @brief               Execute RESET state
//! @details             Restores minimum outputs and clears runtime fault state
//!                      when the safe restart temperature condition is reached.
//!
//*************************************************************************************************
void ResetState(void)
{
    if (!IsServiceTimer250msExpired())
    {
        return;
    }

    ClearServiceTimer250msFlag();

    if (GetTempSensor() <= SAFE_RESTART_TEMP)
    {
        runtime_data.fault_active = 0;
        runtime_data.cooling_demand = 0;

        PIController_Reset(&pi_controller, 0.0f);

        CoolingControl_SetMinOutputs(&cooling_config,
                                     &runtime_data.pump_command,
                                     &runtime_data.fan_command);

        ApplyOutputs();

        SetState(IsPowerInputEnabled() ? INIT : IDLE);
    }
}

/* ========================================================= */
/* Control / logging / service                               */
/* ========================================================= */

//*************************************************************************************************
//  RunControlTask50ms()
//*************************************************************************************************
//! @brief               Execute 50 ms control task
//! @details             Updates sensor data, performs CAN transfer, runs PI control,
//!                      maps demand to actuators, updates the thermal model, and
//!                      checks settle criteria.
//!
//*************************************************************************************************
static void RunControlTask50ms(void)
{
    float normalized_cooling_demand;
    float heat_rejection;
    float delta_temperature;
    unsigned long now_ms;
    float absolute_error;
    int can_temperature_c;

    // step 1:
    // update the local temperature sensor value from the internal thermal model
    // this represents the plant temperature at the start of this control cycle
    UpdateSensorFromModel();

    // step 2:
    // simulate sensor communication over CAN by sending the current sensor value
    (void)CanBus_SendTemperature(GetTempSensor());

    // poll the CAN queue and cache the latest received project frames
    CanBus_Poll();

    // step 3:
    // use the latest CAN-received temperature if a new value is available
    // this makes the PI controller consume the CAN-transferred sensor value
    can_temperature_c = GetTempSensor();
    if (ReceiveTemperatureFromCan(&can_temperature_c) > 0)
    {
        SetTempSensor(can_temperature_c);
    }

    // step 4:
    // if the modeled temperature reaches the shutdown threshold,
    // raise a fault and move to ERROR_STATE immediately
    if (plant_model.model_temp_c >= (float)MAX_ALLOWED_TEMP)
    {
        runtime_data.fault_active = 1;
        SetState(ERROR_STATE);
        return;
    }

    // step 5:
    // calculate overall cooling demand from measured temperature and target temperature
    // using the discrete incremental PI controller formula
    //
    // reference: https://imperix.com/doc/implementation/pi-controller
    //
    // e[k] = measured_temp - target_temp
    // u[k] = u[k-1] + kp * ( e[k] - e[k-1] ) + ki * Ts * e[k]
    //
    // the result is a bounded demand value in the range 0..100
    runtime_data.cooling_demand = PIController_Update(&pi_controller,
                                                      (float)GetTempSensor(),
                                                      test_config.target_temp_c);

    // step 6:
    // map the single cooling-demand value into pump and fan commands
    // using the project pump-first / fan-later cooling strategy
    CoolingControl_MapDemandToActuators(runtime_data.cooling_demand,
                                        &cooling_config,
                                        &runtime_data.pump_command,
                                        &runtime_data.fan_command);

    // step 7:
    // simulate actuator command transfer over CAN and then apply the
    // latest received commands to the local dummy actuator modules
    ApplyOutputs();

    // step 8:
    // normalize cooling demand for use in the thermal plant equation
    // demand 0..100 becomes 0.0..1.0
    normalized_cooling_demand = ((float)runtime_data.cooling_demand) / 100.0f;

    // step 9:
    // compute the heat rejection term of the lumped thermal model
    // this combines passive cooling and active cooling based on controller demand
    //
    // reference: https://lin-web.clarkson.edu/projects/subramanian/ch330/notes/Unsteady%20Heat%20Transfer%20-%20Lumped%20Thermal%20Capacity%20Model.pdf
    //
    // project equation form:
    // T[k+1] = T[k] + (Ts / Cth) *
    //          (Ploss - (Kpass + Kcool * u_norm) * (T[k] - Tamb))
    heat_rejection = (plant_model.k_pass + (plant_model.k_cool * normalized_cooling_demand)) *
                     (plant_model.model_temp_c - (float)runtime_data.ambient_temperature_c);

    // calculate temperature change for this control period
    delta_temperature = (CONTROL_PERIOD_SEC / plant_model.c_th) *
                        (plant_model.power_loss - heat_rejection);

    // apply the thermal update to the internal model temperature
    plant_model.model_temp_c += delta_temperature;

    // do not allow the modeled temperature to fall below ambient
    if (plant_model.model_temp_c < (float)runtime_data.ambient_temperature_c)
    {
        plant_model.model_temp_c = (float)runtime_data.ambient_temperature_c;
    }

    // update the dummy sensor again so it reflects the new plant temperature
    // after the thermal model update
    UpdateSensorFromModel();

    // step 10:
    // evaluate settling logic by checking how close the model temperature is
    // to the target temperature
    now_ms = GetTimerTimeMs();
    absolute_error = AbsFloat(plant_model.model_temp_c - test_config.target_temp_c);

    // if temperature is inside the settle band, start or continue hold timing
    if (absolute_error <= SETTLE_BAND_C)
    {
        if (test_result.settle_start_ms == 0UL)
        {
            // first time entering the settle band
            test_result.settle_start_ms = now_ms;
        }
        else if ((now_ms - test_result.settle_start_ms) >= SETTLE_HOLD_TIME_MS)
        {
            // temperature stayed inside the settle band long enough
            // mark the test as complete and passed
            test_result.complete = 1;
            test_result.pass = 1;
            test_result.settle_time_ms = now_ms;
        }
    }
    else
    {
        // if temperature leaves the settle band, reset the hold timer
        test_result.settle_start_ms = 0UL;
    }
}

//*************************************************************************************************
//  RunLoggingTask100ms()
//*************************************************************************************************
//! @brief               Execute 100 ms logging task
//! @details             Writes current runtime values through the logger module.
//!
//*************************************************************************************************
static void RunLoggingTask100ms(void)
{
    LoggerWrite(GetTimerTimeMs(),
                GetState(),
                GetTempSensor(),
                runtime_data.ambient_temperature_c,
                runtime_data.cooling_demand,
                GetPumpSpeed(),
                GetFanSpeed(),
                runtime_data.fault_active);
}

//*************************************************************************************************
//  RunServiceTask250ms()
//*************************************************************************************************
//! @brief               Execute 250 ms service task
//! @details             Services the watchdog simulation.
//!
//*************************************************************************************************
static void RunServiceTask250ms(void)
{
    KickWatchdog();
}

/* ========================================================= */
/* Small helpers                                             */
/* ========================================================= */

//*************************************************************************************************
//  ResetRuntimeData()
//*************************************************************************************************
//! @brief               Reset runtime data
//! @details             Clears test runtime flags and actuator command values.
//!
//*************************************************************************************************
static void ResetRuntimeData(void)
{
    runtime_data.valid_power_count = 0;
    runtime_data.cooling_demand = 0;
    runtime_data.fault_active = 0;
    runtime_data.ambient_temperature_c = AMBIENT_TEMPERATURE_C;
    runtime_data.pump_command = 0;
    runtime_data.fan_command = 0;
}

//*************************************************************************************************
//  ResetTestResult()
//*************************************************************************************************
//! @brief               Reset test result state
//! @details             Clears completion, pass, and settle timing information.
//!
//*************************************************************************************************
static void ResetTestResult(void)
{
    test_result.complete = 0;
    test_result.pass = 0;
    test_result.settle_start_ms = 0UL;
    test_result.settle_time_ms = 0UL;
}

//*************************************************************************************************
//  ApplyOutputs()
//*************************************************************************************************
//! @brief               Apply actuator outputs through CAN simulation path
//! @details             Sends pump and fan commands over CAN, polls cached values,
//!                      and applies the latest received actuator commands locally.
//!
//*************************************************************************************************
static void ApplyOutputs(void)
{
    int rx_pump_cmd;
    int rx_fan_cmd;

    // send commands over CAN
    (void)CanBus_SendPumpCommand(runtime_data.pump_command);
    (void)CanBus_SendFanCommand(runtime_data.fan_command);

    // cache all available CAN frames
    CanBus_Poll();

    // receive latest cached commands
    rx_pump_cmd = runtime_data.pump_command;
    if (ReceivePumpCommandFromCan(&rx_pump_cmd) > 0)
    {
        runtime_data.pump_command = rx_pump_cmd;
    }

    rx_fan_cmd = runtime_data.fan_command;
    if (ReceiveFanCommandFromCan(&rx_fan_cmd) > 0)
    {
        runtime_data.fan_command = rx_fan_cmd;
    }

    SetPumpSpeed(runtime_data.pump_command);
    SetFanSpeed(runtime_data.fan_command);
}

//*************************************************************************************************
//  UpdateSensorFromModel()
//*************************************************************************************************
//! @brief               Update sensor from internal thermal model
//! @details             Converts model temperature to nearest integer sensor value.
//!
//*************************************************************************************************
static void UpdateSensorFromModel(void)
{
    SetTempSensor((int)(plant_model.model_temp_c + 0.5f));
}

//*************************************************************************************************
//  ForceMaxCooling()
//*************************************************************************************************
//! @brief               Force maximum cooling outputs
//! @details             Sets both actuator outputs to maximum and applies them.
//!
//*************************************************************************************************
static void ForceMaxCooling(void)
{
    CoolingControl_SetMaxOutputs(&runtime_data.pump_command,
                                 &runtime_data.fan_command);
    ApplyOutputs();
}

//*************************************************************************************************
//  ReceiveTemperatureFromCan()
//*************************************************************************************************
//! @brief                           Get latest cached temperature from CAN layer
//! @details
//!
//! @param[out]  temperature_c:      latest cached temperature value
//!
//! @return                          return 1 when a new value is available
//! @return                          return 0 when no new value is available
//*************************************************************************************************
static int ReceiveTemperatureFromCan(int *temperature_c)
{
    return CanBus_ReceiveTemperature(temperature_c);
}

//*************************************************************************************************
//  ReceivePumpCommandFromCan()
//*************************************************************************************************
//! @brief                     Get latest cached pump command from CAN layer
//! @details
//!
//! @param[out]  pump_cmd:     latest cached pump command
//!
//! @return                    return 1 when a new value is available
//! @return                    return 0 when no new value is available
//*************************************************************************************************
static int ReceivePumpCommandFromCan(int *pump_cmd)
{
    return CanBus_ReceivePumpCommand(pump_cmd);
}

//*************************************************************************************************
//  ReceiveFanCommandFromCan()
//*************************************************************************************************
//! @brief                    Get latest cached fan command from CAN layer
//! @details
//!
//! @param[out]  fan_cmd:     latest cached fan command
//!
//! @return                   return 1 when a new value is available
//! @return                   return 0 when no new value is available
//*************************************************************************************************
static int ReceiveFanCommandFromCan(int *fan_cmd)
{
    return CanBus_ReceiveFanCommand(fan_cmd);
}

//*************************************************************************************************
//  AbsFloat()
//*************************************************************************************************
//! @brief               Get absolute value of floating-point number
//! @details
//!
//! @param[in]  value:   floating-point input value
//!
//! @return              return absolute floating-point value
//*************************************************************************************************
static float AbsFloat(float value)
{
    return (value < 0.0f) ? -value : value;
}