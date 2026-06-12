#ifndef COOLING_CONTROL_H
#define COOLING_CONTROL_H

/* for gtest / C++ unit test compatibility */
#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    int pump_min_run;
    int pump_mid;
    int pump_max;

    int fan_min;
    int fan_min_run;
    int fan_max;

    int fan_enable_threshold;
} CoolingControlConfig;

//*************************************************************************************************
//  CoolingControl_InitDefaultConfig()
//*************************************************************************************************
//! @brief                       Initialize default cooling-control configuration
//! @details                     Loads default pump and fan mapping values into the
//!                              provided configuration object.
//!
//! @param[in,out]  config:      cooling-control configuration object
//!
//*************************************************************************************************
void CoolingControl_InitDefaultConfig(CoolingControlConfig *config);

//*************************************************************************************************
//  CoolingControl_ClampDemand()
//*************************************************************************************************
//! @brief                         Clamp cooling demand to valid range
//! @details
//!
//! @param[in]  cooling_demand:    cooling demand input value
//!
//! @return                        return clamped cooling demand
//*************************************************************************************************
int CoolingControl_ClampDemand(int cooling_demand);

//*************************************************************************************************
//  CoolingControl_MapDemandToActuators()
//*************************************************************************************************
//! @brief                      Map cooling demand to pump and fan commands
//! @details                    Applies the project cooling strategy to generate
//!                             actuator command outputs.
//!
//! @param[in]      cooling_demand: cooling demand input value
//! @param[in]      config:         cooling-control configuration object
//! @param[out]     pump_cmd:       mapped pump command
//! @param[out]     fan_cmd:        mapped fan command
//!
//*************************************************************************************************
void CoolingControl_MapDemandToActuators(int cooling_demand,
                                         const CoolingControlConfig *config,
                                         int *pump_cmd,
                                         int *fan_cmd);

//*************************************************************************************************
//  CoolingControl_SetMaxOutputs()
//*************************************************************************************************
//! @brief                    Force actuator outputs to maximum
//! @details
//!
//! @param[out]  pump_cmd:    pump output command
//! @param[out]  fan_cmd:     fan output command
//!
//*************************************************************************************************
void CoolingControl_SetMaxOutputs(int *pump_cmd, int *fan_cmd);

//*************************************************************************************************
//  CoolingControl_SetMinOutputs()
//*************************************************************************************************
//! @brief                        Set actuator outputs to configured minimum values
//! @details                      Loads the configured minimum pump and fan outputs.
//!
//! @param[in]      config:       cooling-control configuration object
//! @param[out]     pump_cmd:     minimum pump output command
//! @param[out]     fan_cmd:      minimum fan output command
//!
//*************************************************************************************************
void CoolingControl_SetMinOutputs(const CoolingControlConfig *config,
                                  int *pump_cmd,
                                  int *fan_cmd);

#ifdef __cplusplus
}
#endif

#endif