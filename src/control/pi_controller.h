#ifndef PI_CONTROLLER_H
#define PI_CONTROLLER_H

/* for gtest / C++ unit test compatibility */
#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    float kp;
    float ki;
    float controller_sample_time;

    float min_controller_output;
    float max_controller_output;

    float output;
    float previous_error;

    int is_initialized;
} PIController;

//*************************************************************************************************
//  PIController_Init()
//*************************************************************************************************
//! @brief                                    Initialize PI controller object
//! @details                                  Stores gains, sample time, output limits,
//!                                           and initial controller state.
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
                      float initial_controller_output);

//*************************************************************************************************
//  PIController_Reset()
//*************************************************************************************************
//! @brief                                    Reset PI controller runtime state
//! @details                                  Restores output and clears previous error.
//!
//! @param[in,out]  controller:               PI controller object
//! @param[in]      initial_controller_output: reset output value
//!
//*************************************************************************************************
void PIController_Reset(PIController *controller, float initial_controller_output);

//*************************************************************************************************
//  PIController_UpdateRaw()
//*************************************************************************************************
//! @brief                           Update PI controller and return raw output
//! @details                         Runs the discrete PI update and returns the
//!                                  floating-point controller output.
//!
//! @param[in,out]  controller:      PI controller object
//! @param[in]      measured_temp:   current measured temperature
//! @param[in]      target_temp:     target temperature
//!
//! @return                          return raw floating-point controller output
//*************************************************************************************************
float PIController_UpdateRaw(PIController *controller,
                             float measured_temp,
                             float target_temp);

//*************************************************************************************************
//  PIController_Update()
//*************************************************************************************************
//! @brief                           Update PI controller and return integer output
//! @details                         Runs the PI update and returns rounded integer
//!                                  output for actuator mapping.
//!
//! @param[in,out]  controller:      PI controller object
//! @param[in]      measured_temp:   current measured temperature
//! @param[in]      target_temp:     target temperature
//!
//! @return                          return integer controller output
//*************************************************************************************************
int PIController_Update(PIController *controller,
                        float measured_temp,
                        float target_temp);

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
int PIController_IsInitialized(const PIController *controller);

#ifdef __cplusplus
}
#endif

#endif