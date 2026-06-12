#include <stddef.h>
#include "pi_controller.h"

//*************************************************************************************************
//  ClampFloat()
//*************************************************************************************************
//! @brief                           Clamp floating-point value within a range
//! @details                         Used internally for controller output limiting.
//!
//! @param[in]  value:               input value to clamp
//! @param[in]  min_value:           minimum allowed value
//! @param[in]  max_value:           maximum allowed value
//!
//! @return                          return clamped floating-point value
//*************************************************************************************************
static float ClampFloat(float value, float min_value, float max_value)
{
    if (value < min_value)
    {
        return min_value;
    }

    if (value > max_value)
    {
        return max_value;
    }

    return value;
}

//*************************************************************************************************
//  PIController_Init()
//*************************************************************************************************
//! @brief                                    Initialize PI controller object
//! @details                                  Stores controller gains, sample time, output limits,
//!                                           initial output, and clears previous error.
//!
//! @param[in,out]  controller:               PI controller object
//! @param[in]      kp:                       proportional gain
//! @param[in]      ki:                       integral gain
//! @param[in]      controller_sample_time:   controller sample time
//! @param[in]      min_controller_output:    minimum controller output
//! @param[in]      max_controller_output:    maximum controller output
//! @param[in]      initial_controller_output: initial controller output
//!
//! @return                                   return 1 on success, otherwise 0
//*************************************************************************************************
int PIController_Init(PIController *controller,
                      float kp,
                      float ki,
                      float controller_sample_time,
                      float min_controller_output,
                      float max_controller_output,
                      float initial_controller_output)
{
    if (controller == NULL)
    {
        return 0;
    }

    if (controller_sample_time <= 0.0f)
    {
        return 0;
    }

    if (max_controller_output < min_controller_output)
    {
        return 0;
    }

    controller->kp = kp;
    controller->ki = ki;
    controller->controller_sample_time = controller_sample_time;
    controller->min_controller_output = min_controller_output;
    controller->max_controller_output = max_controller_output;
    controller->output = ClampFloat(initial_controller_output,
                                    min_controller_output,
                                    max_controller_output);
    controller->previous_error = 0.0f;
    controller->is_initialized = 1;

    return 1;
}

//*************************************************************************************************
//  PIController_Reset()
//*************************************************************************************************
//! @brief                                    Reset PI controller runtime state
//! @details                                  Restores controller output to the provided initial
//!                                           value and clears previous error.
//!
//! @param[in,out]  controller:               PI controller object
//! @param[in]      initial_controller_output: reset output value
//!
//*************************************************************************************************
void PIController_Reset(PIController *controller, float initial_controller_output)
{
    if (controller == NULL)
    {
        return;
    }

    controller->output = ClampFloat(initial_controller_output,
                                    controller->min_controller_output,
                                    controller->max_controller_output);

    controller->previous_error = 0.0f;
}

//*************************************************************************************************
//  PIController_UpdateRaw()
//*************************************************************************************************
//! @brief                           Update PI controller and return raw floating output
//! @details                         Uses incremental PI form based on current temperature
//!                                  error and previous error.
//!
//! @param[in,out]  controller:      PI controller object
//! @param[in]      measured_temp:   current measured temperature
//! @param[in]      target_temp:     target temperature
//!
//! @return                          return raw controller output as float
//*************************************************************************************************
float PIController_UpdateRaw(PIController *controller,
                             float measured_temp,
                             float target_temp)
{
    float error;
    float output;

    if ((controller == NULL) || (controller->is_initialized == 0))
    {
        return 0.0f;
    }

    error = measured_temp - target_temp;

    // using discrete incremental PI controller formula
    // reference: https://imperix.com/doc/implementation/pi-controller
    //
    // e[k] = measured_temp - target_temp
    // u[k] = u[k-1] + kp * ( e[k] - e[k-1] ) + ki * Ts * e[k]

    output = controller->output
           + (controller->kp * (error - controller->previous_error))
           + (controller->ki * controller->controller_sample_time * error);

    output = ClampFloat(output,
                        controller->min_controller_output,
                        controller->max_controller_output);

    controller->output = output;
    controller->previous_error = error;

    return controller->output;
}

//*************************************************************************************************
//  PIController_Update()
//*************************************************************************************************
//! @brief                           Update PI controller and return integer demand
//! @details                         Converts raw floating controller output to rounded
//!                                  integer demand value for actuator mapping.
//!
//! @param[in,out]  controller:      PI controller object
//! @param[in]      measured_temp:   current measured temperature
//! @param[in]      target_temp:     target temperature
//!
//! @return                          return integer controller output
//*************************************************************************************************
int PIController_Update(PIController *controller,
                        float measured_temp,
                        float target_temp)
{
    float raw_output;

    raw_output = PIController_UpdateRaw(controller, measured_temp, target_temp);

    if (raw_output <= 0.0f)
    {
        return 0;
    }

    return (int)(raw_output + 0.5f);
}

//*************************************************************************************************
//  PIController_IsInitialized()
//*************************************************************************************************
//! @brief                          Get PI controller initialization state
//! @details
//!
//! @param[in]  controller:         PI controller object
//!
//! @return                         return initialization state
//*************************************************************************************************
int PIController_IsInitialized(const PIController *controller)
{
    if (controller == NULL)
    {
        return 0;
    }

    return controller->is_initialized;
}