#ifndef LOGGER_H
#define LOGGER_H

#include "state_machine.h"

//*************************************************************************************************
//  LoggerInit()
//*************************************************************************************************
//! @brief               Initialize logger simulation
//! @details             Initializes logger resources for the application.
//!
//! @return              return 1 on success, otherwise 0
//*************************************************************************************************
int LoggerInit(void);

//*************************************************************************************************
//  LoggerDeInit()
//*************************************************************************************************
//! @brief               Deinitialize logger simulation
//! @details             Releases logger resources.
//!
//*************************************************************************************************
void LoggerDeInit(void);

//*************************************************************************************************
//  LoggerWriteHeader()
//*************************************************************************************************
//! @brief               Write logger header
//! @details             Writes the initial logger header record.
//!
//*************************************************************************************************
void LoggerWriteHeader(void);

//*************************************************************************************************
//  LoggerWrite()
//*************************************************************************************************
//! @brief                            Write one logger record
//! @details                          Writes one application status record.
//!
//! @param[in]  timestamp_ms:         current timestamp in milliseconds
//! @param[in]  state:                current application state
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
                 int fault_active);

#endif