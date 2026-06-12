#include "fan.h"

static int fan_speed = 0;
static int fan_init = 0;   // disabled at start

//*************************************************************************************************
//  FanInit()
//*************************************************************************************************
//! @brief               Initialize fan simulation
//! @details             Enables the fan module and clears the fan speed.
//!
//! @return              return initialization state
//*************************************************************************************************
int FanInit(void)
{
    fan_init = 1;
    fan_speed = 0;

    return fan_init;
}

//*************************************************************************************************
//  IsFanInitialized()
//*************************************************************************************************
//! @brief               Get fan initialization state
//! @details
//!
//! @return              return fan initialization state
//*************************************************************************************************
int IsFanInitialized(void)
{
    return fan_init;
}

//*************************************************************************************************
//  GetFanSpeed()
//*************************************************************************************************
//! @brief               Get current fan speed
//! @details
//!
//! @return              return current fan speed
//*************************************************************************************************
int GetFanSpeed(void)
{
    return fan_speed;
}

//*************************************************************************************************
//  SetFanSpeed()
//*************************************************************************************************
//! @brief              Set current fan speed
//! @details            Fan speed is only updated if the fan module has been initialized.
//!
//! @param[in]  val:    fan speed command value
//!
//*************************************************************************************************
void SetFanSpeed(int val)
{
    if (!fan_init)
    {
        return;
    }

    if (val < 0)
    {
        val = 0;
    }
    else if (val > 100)
    {
        val = 100;
    }

    fan_speed = val;
}