#include "app.h"

#include "state_machine.h"
#include "scheduler.h"
#include "timer.h"
#include "logger.h"
#include "power_input.h"
#include "temp_sensor.h"
#include "config.h"
#include "can_bus.h"

//*************************************************************************************************
//  AppInit()
//*************************************************************************************************
//! @brief               Initialize application
//! @details             Initializes timer, scheduler, logger, local default inputs,
//!                      CAN bus simulation, and the initial app state.
//!
//! @return              return 1 on success, otherwise 0
//*************************************************************************************************
int AppInit(void)
{
    TimerInit();
    SchedulerInit();

    if (!LoggerInit())
    {
        /* dummy logger for now */
    }

    LoggerWriteHeader();

    DisablePowerInput();
    SetTempSensor(AMBIENT_TEMPERATURE_C);

    if (!CanBus_Init("vcan0"))
    {
        LoggerDeInit();
        return 0;
    }

    SetState(IDLE);

    return 1;
}

//*************************************************************************************************
//  AppStep()
//*************************************************************************************************
//! @brief               Execute one application step
//! @details             Runs one state-machine step.
//!
//*************************************************************************************************
void AppStep(void)
{
    StateMachineStep();
}

//*************************************************************************************************
//  AppDeInit()
//*************************************************************************************************
//! @brief               Deinitialize application
//! @details             Shuts down CAN bus simulation and logger resources.
//!
//*************************************************************************************************
void AppDeInit(void)
{
    CanBus_DeInit();
    LoggerDeInit();
}