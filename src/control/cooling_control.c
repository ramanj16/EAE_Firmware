#include "cooling_control.h"
#include "config.h"

//*************************************************************************************************
//  ClampInt()
//*************************************************************************************************
//! @brief                   Clamp integer value within a range
//! @details                 Used internally for cooling demand and actuator command limits.
//!
//! @param[in]  value:       input value to clamp
//! @param[in]  min_value:   minimum allowed value
//! @param[in]  max_value:   maximum allowed value
//!
//! @return                  return clamped integer value
//*************************************************************************************************
static int ClampInt(int value, int min_value, int max_value)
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
//  MapRange()
//*************************************************************************************************
//! @brief                 Map one integer range to another
//! @details               Performs a linear integer mapping from one range to another.
//!                        If the input range is invalid, the function returns the
//!                        output minimum. If the input value is below or above the
//!                        input range, the function saturates to the corresponding
//!                        output boundary.
//!
//! @param[in]  value:     input value to map
//! @param[in]  in_min:    input range minimum
//! @param[in]  in_max:    input range maximum
//! @param[in]  out_min:   output range minimum
//! @param[in]  out_max:   output range maximum
//!
//! @return                return mapped integer value
//*************************************************************************************************
static int MapRange(int value,
                    int in_min,
                    int in_max,
                    int out_min,
                    int out_max)
{
    long numerator;
    long denominator;
    long result;

    // if input range is invalid then return output minimum
    if (in_max <= in_min)
    {
        return out_min;
    }

    // if input value is below range then clamp to output minimum
    if (value <= in_min)
    {
        return out_min;
    }

    // if input value is above range then clamp to output maximum
    if (value >= in_max)
    {
        return out_max;
    }

    // using linear interpolation / linear mapping formula
    // reference: https://en.wikipedia.org/wiki/Linear_interpolation

    // scale the input position within the input range
    numerator = (long)(value - in_min) * (long)(out_max - out_min);
    denominator = (long)(in_max - in_min);

    // add the scaled result to the output minimum
    result = (long)out_min + (numerator / denominator);

    return (int)result;
}

//*************************************************************************************************
//  CoolingControl_InitDefaultConfig()
//*************************************************************************************************
//! @brief                       Initialize default cooling-control configuration
//! @details                     Loads project default pump and fan mapping values from config.h.
//!
//! @param[in,out]  config:      cooling-control configuration object
//!
//*************************************************************************************************
void CoolingControl_InitDefaultConfig(CoolingControlConfig *config)
{
    if (config == 0)
    {
        return;
    }

    config->pump_min_run = PUMP_MIN_RUN_DEFAULT;
    config->pump_mid = PUMP_MID_DEFAULT;
    config->pump_max = PUMP_MAX_DEFAULT;

    config->fan_min = FAN_MIN_DEFAULT;
    config->fan_min_run = FAN_MIN_RUN_DEFAULT;
    config->fan_max = FAN_MAX_DEFAULT;

    config->fan_enable_threshold = FAN_ENABLE_THRESHOLD_DEFAULT;
}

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
int CoolingControl_ClampDemand(int cooling_demand)
{
    return ClampInt(cooling_demand, COOLING_DEMAND_MIN, COOLING_DEMAND_MAX);
}

//*************************************************************************************************
//  CoolingControl_MapDemandToActuators()
//*************************************************************************************************
//! @brief                      Map cooling demand to pump and fan commands
//! @details                    Implements the project pump-first / fan-later mapping strategy.
//!                             Below the fan enable threshold, only pump output increases.
//!                             Above the threshold, both pump and fan are mapped.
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
                                         int *fan_cmd)
{
    CoolingControlConfig local_config;
    const CoolingControlConfig *active_config;
    int demand;

    if ((pump_cmd == 0) || (fan_cmd == 0))
    {
        return;
    }

    demand = CoolingControl_ClampDemand(cooling_demand);

    if (config == 0)
    {
        CoolingControl_InitDefaultConfig(&local_config);
        active_config = &local_config;
    }
    else
    {
        active_config = config;
    }

    if (demand < active_config->fan_enable_threshold)
    {
        *pump_cmd = MapRange(demand,
                             COOLING_DEMAND_MIN,
                             active_config->fan_enable_threshold,
                             active_config->pump_min_run,
                             active_config->pump_mid);

        *fan_cmd = active_config->fan_min;
    }
    else
    {
        *pump_cmd = MapRange(demand,
                             active_config->fan_enable_threshold,
                             COOLING_DEMAND_MAX,
                             active_config->pump_mid,
                             active_config->pump_max);

        *fan_cmd = MapRange(demand,
                            active_config->fan_enable_threshold,
                            COOLING_DEMAND_MAX,
                            active_config->fan_min_run,
                            active_config->fan_max);
    }

    *pump_cmd = ClampInt(*pump_cmd, COOLING_DEMAND_MIN, COOLING_DEMAND_MAX);
    *fan_cmd = ClampInt(*fan_cmd, COOLING_DEMAND_MIN, COOLING_DEMAND_MAX);
}

//*************************************************************************************************
//  CoolingControl_SetMaxOutputs()
//*************************************************************************************************
//! @brief                    Force actuator outputs to maximum
//! @details                  Used for error-state maximum cooling behavior.
//!
//! @param[out]  pump_cmd:    pump output command
//! @param[out]  fan_cmd:     fan output command
//!
//*************************************************************************************************
void CoolingControl_SetMaxOutputs(int *pump_cmd, int *fan_cmd)
{
    if (pump_cmd != 0)
    {
        *pump_cmd = COOLING_DEMAND_MAX;
    }

    if (fan_cmd != 0)
    {
        *fan_cmd = COOLING_DEMAND_MAX;
    }
}

//*************************************************************************************************
//  CoolingControl_SetMinOutputs()
//*************************************************************************************************
//! @brief                        Set actuator outputs to configured minimum values
//! @details                      Loads minimum pump and fan outputs from the provided
//!                               cooling-control configuration.
//!
//! @param[in]      config:       cooling-control configuration object
//! @param[out]     pump_cmd:     minimum pump output command
//! @param[out]     fan_cmd:      minimum fan output command
//!
//*************************************************************************************************
void CoolingControl_SetMinOutputs(const CoolingControlConfig *config,
                                  int *pump_cmd,
                                  int *fan_cmd)
{
    CoolingControlConfig local_config;
    const CoolingControlConfig *active_config;

    if (config == 0)
    {
        CoolingControl_InitDefaultConfig(&local_config);
        active_config = &local_config;
    }
    else
    {
        active_config = config;
    }

    if (pump_cmd != 0)
    {
        *pump_cmd = active_config->pump_min_run;
    }

    if (fan_cmd != 0)
    {
        *fan_cmd = active_config->fan_min;
    }
}