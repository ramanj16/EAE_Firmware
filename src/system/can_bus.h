#ifndef CAN_BUS_H
#define CAN_BUS_H

#include <stdint.h>

/* for C++ compatibility */
#ifdef __cplusplus
extern "C" {
#endif

#define CAN_ID_TEMP_SENSOR   0x100U
#define CAN_ID_PUMP_COMMAND  0x200U
#define CAN_ID_FAN_COMMAND   0x201U

//*************************************************************************************************
//  CanBus_Init()
//*************************************************************************************************
//! @brief                             Initialize CAN bus interface
//! @details                           Creates and initializes the SocketCAN interface for
//!                                    the supplied CAN device name.
//!
//! @param[in]  can_interface_name:    CAN interface name such as "vcan0"
//!
//! @return                            return 1 on success, otherwise 0
//*************************************************************************************************
int CanBus_Init(const char *can_interface_name);

//*************************************************************************************************
//  CanBus_DeInit()
//*************************************************************************************************
//! @brief               Deinitialize CAN bus interface
//! @details             Closes and clears CAN bus runtime resources.
//!
//*************************************************************************************************
void CanBus_DeInit(void);

//*************************************************************************************************
//  CanBus_IsInitialized()
//*************************************************************************************************
//! @brief               Check whether CAN bus is initialized
//! @details
//!
//! @return              return initialization state
//*************************************************************************************************
int CanBus_IsInitialized(void);

//*************************************************************************************************
//  CanBus_SendTemperature()
//*************************************************************************************************
//! @brief                      Send temperature value over CAN
//! @details                    Sends temperature payload using the project
//!                             temperature CAN identifier.
//!
//! @param[in]  temperature_c:  temperature value in degree C
//!
//! @return                     return 1 on success, otherwise 0
//*************************************************************************************************
int CanBus_SendTemperature(int temperature_c);

//*************************************************************************************************
//  CanBus_SendPumpCommand()
//*************************************************************************************************
//! @brief               Send pump command over CAN
//! @details
//!
//! @param[in]  pump_cmd: pump command value
//!
//! @return              return 1 on success, otherwise 0
//*************************************************************************************************
int CanBus_SendPumpCommand(int pump_cmd);

//*************************************************************************************************
//  CanBus_SendFanCommand()
//*************************************************************************************************
//! @brief               Send fan command over CAN
//! @details
//!
//! @param[in]  fan_cmd:  fan command value
//!
//! @return              return 1 on success, otherwise 0
//*************************************************************************************************
int CanBus_SendFanCommand(int fan_cmd);

//*************************************************************************************************
//  CanBus_Poll()
//*************************************************************************************************
//! @brief               Poll and cache available CAN frames
//! @details             Drains all currently available frames from the CAN socket
//!                      and updates cached values for known project CAN identifiers.
//!
//*************************************************************************************************
void CanBus_Poll(void);

//*************************************************************************************************
//  CanBus_ReceiveFrame()
//*************************************************************************************************
//! @brief                              Receive one raw CAN frame
//! @details                            Reads one frame directly from the CAN socket.
//!
//! @param[out] can_id:                 received CAN identifier
//! @param[out] data:                   destination buffer for received payload bytes
//! @param[out] num_payload_bytes:      received payload length
//!
//! @return                             return 1 when a frame is received
//! @return                             return 0 when no frame is available
//! @return                             return -1 on socket/read error
//*************************************************************************************************
int CanBus_ReceiveFrame(uint32_t *can_id, uint8_t *data, uint8_t *num_payload_bytes);

//*************************************************************************************************
//  CanBus_ReceiveTemperature()
//*************************************************************************************************
//! @brief                           Get latest cached temperature value
//! @details                         Returns the latest cached temperature value for
//!                                  the temperature CAN identifier.
//!
//! @param[out]  temperature_c:      latest cached temperature value
//!
//! @return                          return 1 when a new value is available
//! @return                          return 0 when no new value is available
//*************************************************************************************************
int CanBus_ReceiveTemperature(int *temperature_c);

//*************************************************************************************************
//  CanBus_ReceivePumpCommand()
//*************************************************************************************************
//! @brief                     Get latest cached pump command
//! @details                   Returns the latest cached pump command value for
//!                            the pump-command CAN identifier.
//!
//! @param[out]  pump_cmd:     latest cached pump command
//!
//! @return                    return 1 when a new value is available
//! @return                    return 0 when no new value is available
//*************************************************************************************************
int CanBus_ReceivePumpCommand(int *pump_cmd);

//*************************************************************************************************
//  CanBus_ReceiveFanCommand()
//*************************************************************************************************
//! @brief                    Get latest cached fan command
//! @details                  Returns the latest cached fan command value for
//!                           the fan-command CAN identifier.
//!
//! @param[out]  fan_cmd:     latest cached fan command
//!
//! @return                   return 1 when a new value is available
//! @return                   return 0 when no new value is available
//*************************************************************************************************
int CanBus_ReceiveFanCommand(int *fan_cmd);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CAN_BUS_H */
