#include "can_bus.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/socket.h>
#include <net/if.h>
#include <linux/can.h>
#include <linux/can/raw.h>

static int can_socket = -1;
static int can_initialized = 0;

static int last_temperature_c = 0;
static int last_pump_command = 0;
static int last_fan_command = 0;

static int is_temperature_updated = 0;
static int is_pump_command_updated = 0;
static int is_fan_command_updated = 0;

//*************************************************************************************************
//  ClampToByte()
//*************************************************************************************************
//! @brief               Clamp integer value to one-byte range
//! @details             Used for pump and fan command payload values.
//!
//! @param[in]  value:   value to clamp
//!
//! @return              return clamped value in range 0 to 255
//*************************************************************************************************
static int ClampToByte(int value)
{
    if (value < 0)
    {
        return 0;
    }

    if (value > 255)
    {
        return 255;
    }

    return value;
}

//*************************************************************************************************
//  EncodeInt16LE()
//*************************************************************************************************
//! @brief               Encode signed 16-bit integer into little-endian byte array
//! @details             Used for temperature transfer over CAN.
//!
//! @param[in]  value:   signed integer value to encode
//! @param[out] data:    destination byte buffer
//!
//*************************************************************************************************
static void EncodeInt16LE(int value, uint8_t *data)
{
    int16_t encoded_value_16;

    if (data == NULL)
    {
        return;
    }

    if (value > 32767)
    {
        value = 32767;
    }
    else if (value < -32768)
    {
        value = -32768;
    }

    encoded_value_16 = (int16_t)value;

    data[0] = (uint8_t)(encoded_value_16 & 0xFF);
    data[1] = (uint8_t)((encoded_value_16 >> 8) & 0xFF);
}

//*************************************************************************************************
//  DecodeInt16LE()
//*************************************************************************************************
//! @brief               Decode signed 16-bit integer from little-endian byte array
//! @details             Used for temperature receive over CAN.
//!
//! @param[in]  data:    source byte buffer
//!
//! @return              return decoded signed integer value
//*************************************************************************************************
static int DecodeInt16LE(const uint8_t *data)
{
    int16_t decoded_value_16;

    if (data == NULL)
    {
        return 0;
    }

    decoded_value_16 = (int16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8));
    return (int)decoded_value_16;
}

//*************************************************************************************************
//  SendFrame()
//*************************************************************************************************
//! @brief                           Send one raw CAN frame
//! @details                         Sends one standard 11-bit CAN frame on the initialized
//!                                  SocketCAN interface.
//!
//! @param[in]  can_id:              standard CAN identifier
//! @param[in]  data:                pointer to frame payload
//! @param[in]  num_payload_bytes:   number of payload bytes
//!
//! @return                          return 1 on success, otherwise 0
//*************************************************************************************************
static int SendFrame(uint32_t can_id, const uint8_t *data, uint8_t num_payload_bytes)
{
    struct can_frame transmit_frame;
    ssize_t bytes_written;

    // frame cannot be sent if CAN bus is not initialized
    if ((can_initialized == 0) || (can_socket < 0))
    {
        return 0;
    }

    // classical CAN payload is limited to 8 bytes
    if (num_payload_bytes > 8U)
    {
        return 0;
    }

    memset(&transmit_frame, 0, sizeof(transmit_frame));

    // use standard 11-bit CAN identifier for this project
    transmit_frame.can_id = (can_id & CAN_SFF_MASK);

    // assign payload length in bytes to the CAN frame length field
    transmit_frame.can_dlc = num_payload_bytes;

    // copy application payload into CAN frame if data is available
    if ((data != NULL) && (num_payload_bytes > 0U))
    {
        memcpy(transmit_frame.data, data, num_payload_bytes);
    }

    // write the full CAN frame to the SocketCAN socket
    bytes_written = write(can_socket, &transmit_frame, sizeof(transmit_frame));
    if (bytes_written != (ssize_t)sizeof(transmit_frame))
    {
        return 0;
    }

    return 1;
}

//*************************************************************************************************
//  CanBus_Init()
//*************************************************************************************************
//! @brief                             Initialize CAN bus interface
//! @details                           Creates a raw SocketCAN socket, binds it to the
//!                                    supplied interface, enables loopback reception for
//!                                    self-sent frames, and sets non-blocking mode.
//!
//! @param[in]  can_interface_name:    CAN interface name such as "vcan0"
//!
//! @return                            return 1 on success, otherwise 0
//*************************************************************************************************
int CanBus_Init(const char *can_interface_name)
{
    struct sockaddr_can can_socket_address;
    unsigned int can_interface_index;
    int socket_flags;
    int receive_own_messages = 1;

    if (can_interface_name == NULL)
    {
        return 0;
    }

    // if already initialized, clean up the existing socket first
    if (can_initialized)
    {
        CanBus_DeInit();
    }

    // create raw CAN socket
    can_socket = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (can_socket < 0)
    {
        return 0;
    }

    // allow this application to receive its own transmitted frames
    // this is important for the vcan0 loopback-based project simulation
    (void)setsockopt(can_socket,
                     SOL_CAN_RAW,
                     CAN_RAW_RECV_OWN_MSGS,
                     &receive_own_messages,
                     sizeof(receive_own_messages));

    // convert interface name such as "vcan0" into interface index
    can_interface_index = if_nametoindex(can_interface_name);
    if (can_interface_index == 0U)
    {
        close(can_socket);
        can_socket = -1;
        return 0;
    }

    memset(&can_socket_address, 0, sizeof(can_socket_address));
    can_socket_address.can_family = AF_CAN;
    can_socket_address.can_ifindex = (int)can_interface_index;

    // bind the socket to the requested CAN interface
    if (bind(can_socket,
             (struct sockaddr *)&can_socket_address,
             sizeof(can_socket_address)) < 0)
    {
        close(can_socket);
        can_socket = -1;
        return 0;
    }

    // put the socket into non-blocking mode so polling does not stall the app
    socket_flags = fcntl(can_socket, F_GETFL, 0);
    if (socket_flags >= 0)
    {
        (void)fcntl(can_socket, F_SETFL, socket_flags | O_NONBLOCK);
    }

    // clear cached received values
    last_temperature_c = 0;
    last_pump_command = 0;
    last_fan_command = 0;

    // clear update flags so no stale data is reported as new
    is_temperature_updated = 0;
    is_pump_command_updated = 0;
    is_fan_command_updated = 0;

    can_initialized = 1;
    return 1;
}

//*************************************************************************************************
//  CanBus_DeInit()
//*************************************************************************************************
//! @brief               Deinitialize CAN bus interface
//! @details             Closes the CAN socket and clears cached update flags.
//!
//*************************************************************************************************
void CanBus_DeInit(void)
{
    if (can_socket >= 0)
    {
        close(can_socket);
        can_socket = -1;
    }

    can_initialized = 0;
    is_temperature_updated = 0;
    is_pump_command_updated = 0;
    is_fan_command_updated = 0;
}

//*************************************************************************************************
//  CanBus_IsInitialized()
//*************************************************************************************************
//! @brief               Check whether CAN bus is initialized
//! @details
//!
//! @return              return initialization state
//*************************************************************************************************
int CanBus_IsInitialized(void)
{
    return can_initialized;
}

//*************************************************************************************************
//  CanBus_SendTemperature()
//*************************************************************************************************
//! @brief                      Send temperature value over CAN
//! @details                    Temperature is encoded as signed 16-bit
//!                             little-endian data.
//!
//! @param[in]  temperature_c:  temperature value in degree C
//!
//! @return                     return 1 on success, otherwise 0
//*************************************************************************************************
int CanBus_SendTemperature(int temperature_c)
{
    uint8_t payload_bytes[2];

    // convert integer temperature into 2-byte little-endian payload
    EncodeInt16LE(temperature_c, payload_bytes);

    // send payload using temperature CAN id
    return SendFrame(CAN_ID_TEMP_SENSOR, payload_bytes, 2U);
}

//*************************************************************************************************
//  CanBus_SendPumpCommand()
//*************************************************************************************************
//! @brief               Send pump command over CAN
//! @details             Pump command is encoded as one byte.
//!
//! @param[in]  pump_cmd: pump command value
//!
//! @return              return 1 on success, otherwise 0
//*************************************************************************************************
int CanBus_SendPumpCommand(int pump_cmd)
{
    uint8_t payload_bytes[1];

    // clamp integer command into one-byte payload range
    payload_bytes[0] = (uint8_t)ClampToByte(pump_cmd);

    // send payload using pump-command CAN id
    return SendFrame(CAN_ID_PUMP_COMMAND, payload_bytes, 1U);
}

//*************************************************************************************************
//  CanBus_SendFanCommand()
//*************************************************************************************************
//! @brief               Send fan command over CAN
//! @details             Fan command is encoded as one byte.
//!
//! @param[in]  fan_cmd:  fan command value
//!
//! @return              return 1 on success, otherwise 0
//*************************************************************************************************
int CanBus_SendFanCommand(int fan_cmd)
{
    uint8_t payload_bytes[1];

    // clamp integer command into one-byte payload range
    payload_bytes[0] = (uint8_t)ClampToByte(fan_cmd);

    // send payload using fan-command CAN id
    return SendFrame(CAN_ID_FAN_COMMAND, payload_bytes, 1U);
}

//*************************************************************************************************
//  CanBus_ReceiveFrame()
//*************************************************************************************************
//! @brief                         Receive one raw CAN frame
//! @details                       Reads one frame from the non-blocking SocketCAN socket.
//!
//! @param[out] can_id:            received CAN identifier
//! @param[out] data:              received CAN payload
//! @param[out] num_payload_bytes: received payload length
//!
//! @return                        return 1 when a frame is received
//! @return                        return 0 when no frame is available
//! @return                        return -1 on socket read error
//*************************************************************************************************
int CanBus_ReceiveFrame(uint32_t *can_id, uint8_t *data, uint8_t *num_payload_bytes)
{
    struct can_frame received_frame;
    ssize_t bytes_read;
    uint8_t payload_length;

    // no receive is possible if CAN bus is not initialized
    if ((can_initialized == 0) || (can_socket < 0))
    {
        return 0;
    }

    // try to read one frame from the CAN socket
    bytes_read = read(can_socket, &received_frame, sizeof(received_frame));
    if (bytes_read < 0)
    {
        // in non-blocking mode, no pending frame is not an error
        if ((errno == EAGAIN) || (errno == EWOULDBLOCK))
        {
            return 0;
        }

        // any other read failure is treated as an error
        return -1;
    }

    // a partial CAN frame is considered invalid
    if (bytes_read != (ssize_t)sizeof(received_frame))
    {
        return -1;
    }

    // get received payload length and protect against invalid values
    payload_length = received_frame.can_dlc;
    if (payload_length > 8U)
    {
        payload_length = 8U;
    }

    // return CAN id to caller if requested
    // handle both extended and standard frame id masks
    if (can_id != NULL)
    {
        if ((received_frame.can_id & CAN_EFF_FLAG) != 0U)
        {
            *can_id = (received_frame.can_id & CAN_EFF_MASK);
        }
        else
        {
            *can_id = (received_frame.can_id & CAN_SFF_MASK);
        }
    }

    // return payload length to caller if requested
    if (num_payload_bytes != NULL)
    {
        *num_payload_bytes = payload_length;
    }

    // copy received payload bytes for caller if requested
    if ((data != NULL) && (payload_length > 0U))
    {
        memcpy(data, received_frame.data, payload_length);
    }

    return 1;
}

//*************************************************************************************************
//  CanBus_Poll()
//*************************************************************************************************
//! @brief               Poll and cache all available CAN frames
//! @details             Drains the receive queue and stores the latest values
//!                      for known project CAN identifiers.
//!
//*************************************************************************************************
void CanBus_Poll(void)
{
    uint32_t received_can_id;
    uint8_t received_data[8];
    uint8_t payload_length;
    int receive_status;

    if ((can_initialized == 0) || (can_socket < 0))
    {
        return;
    }

    // keep reading frames until the non-blocking socket reports no more data
    while (1)
    {
        receive_status = CanBus_ReceiveFrame(&received_can_id,
                                             received_data,
                                             &payload_length);
        if (receive_status <= 0)
        {
            break;
        }

        // cache latest temperature frame and mark it as updated
        if ((received_can_id == CAN_ID_TEMP_SENSOR) && (payload_length >= 2U))
        {
            last_temperature_c = DecodeInt16LE(received_data);
            is_temperature_updated = 1;
        }

        // cache latest pump command frame and mark it as updated
        else if ((received_can_id == CAN_ID_PUMP_COMMAND) && (payload_length >= 1U))
        {
            last_pump_command = (int)received_data[0];
            is_pump_command_updated = 1;
        }

        // cache latest fan command frame and mark it as updated
        else if ((received_can_id == CAN_ID_FAN_COMMAND) && (payload_length >= 1U))
        {
            last_fan_command = (int)received_data[0];
            is_fan_command_updated = 1;
        }
    }
}

//*************************************************************************************************
//  CanBus_ReceiveTemperature()
//*************************************************************************************************
//! @brief                          Get latest cached temperature value
//! @details                        Returns the latest cached temperature if a
//!                                 new temperature frame was received during
//!                                 CanBus_Poll().
//!
//! @param[out]  temperature_c:     latest cached temperature value
//!
//! @return                         return 1 when a new value is available
//! @return                         return 0 when no new value is available
//*************************************************************************************************
int CanBus_ReceiveTemperature(int *temperature_c)
{
    // no value can be returned if pointer is invalid or no new frame was cached
    if ((temperature_c == NULL) || (is_temperature_updated == 0))
    {
        return 0;
    }

    // return latest cached value and clear update flag
    *temperature_c = last_temperature_c;
    is_temperature_updated = 0;
    return 1;
}

//*************************************************************************************************
//  CanBus_ReceivePumpCommand()
//*************************************************************************************************
//! @brief                     Get latest cached pump command
//! @details                   Returns the latest cached pump command if a new
//!                            pump frame was received during CanBus_Poll().
//!
//! @param[out]  pump_cmd:     latest cached pump command
//!
//! @return                    return 1 when a new value is available
//! @return                    return 0 when no new value is available
//*************************************************************************************************
int CanBus_ReceivePumpCommand(int *pump_cmd)
{
    // no value can be returned if pointer is invalid or no new frame was cached
    if ((pump_cmd == NULL) || (is_pump_command_updated == 0))
    {
        return 0;
    }

    // return latest cached value and clear update flag
    *pump_cmd = last_pump_command;
    is_pump_command_updated = 0;
    return 1;
}

//*************************************************************************************************
//  CanBus_ReceiveFanCommand()
//*************************************************************************************************
//! @brief                    Get latest cached fan command
//! @details                  Returns the latest cached fan command if a new
//!                           fan frame was received during CanBus_Poll().
//!
//! @param[out]  fan_cmd:     latest cached fan command
//!
//! @return                   return 1 when a new value is available
//! @return                   return 0 when no new value is available
//*************************************************************************************************
int CanBus_ReceiveFanCommand(int *fan_cmd)
{
    // no value can be returned if pointer is invalid or no new frame was cached
    if ((fan_cmd == NULL) || (is_fan_command_updated == 0))
    {
        return 0;
    }

    // return latest cached value and clear update flag
    *fan_cmd = last_fan_command;
    is_fan_command_updated = 0;
    return 1;
}