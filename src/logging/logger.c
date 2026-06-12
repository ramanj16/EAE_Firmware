#include "logger.h"

//*************************************************************************************************
//  LoggerInit()
//*************************************************************************************************
//! @brief               Initialize logger simulation
//! @details             Dummy logger always returns success in this project.
//!
//! @return              return logger initialization state
//*************************************************************************************************
int LoggerInit(void)
{
    return 1;
}

//*************************************************************************************************
//  LoggerDeInit()
//*************************************************************************************************
//! @brief               Deinitialize logger simulation
//! @details             Dummy logger deinitialization function.
//!
//*************************************************************************************************
void LoggerDeInit(void)
{
    /* dummy */
}

//*************************************************************************************************
//  LoggerWriteHeader()
//*************************************************************************************************
//! @brief               Write logger header
//! @details             Dummy logger header function.
//!
//*************************************************************************************************
void LoggerWriteHeader(void)
{
    /* dummy */
}

//*************************************************************************************************
//  LoggerWrite()
//*************************************************************************************************
//! @brief                            Write one logger record
//! @details                          Dummy logger write function for simulation.
//!
//! @param[in]  timestamp_ms:         current timestamp in milliseconds
//! @param[in]  state:                current app state
//! @param[in]  temperature_c:        current measured temperature
//! @param[in]  ambient_temperature_c: ambient temperature
//! @param[in]  cooling_demand:       current cooling demand
//! @param[in]  pump_speed:           current pump speed
//! @param[in]  fan_speed:            current fan speed
//! @param[in]  fault_active:         current fault flag
//!
//*************************************************************************************************
void LoggerWrite(unsigned long timestamp_ms,
                 AppState state,
                 int temperature_c,
                 int ambient_temperature_c,
                 int cooling_demand,
                 int pump_speed,
                 int fan_speed,
                 int fault_active)
{
    (void)timestamp_ms;
    (void)state;
    (void)temperature_c;
    (void)ambient_temperature_c;
    (void)cooling_demand;
    (void)pump_speed;
    (void)fan_speed;
    (void)fault_active;

    /* dummy logging function */
}