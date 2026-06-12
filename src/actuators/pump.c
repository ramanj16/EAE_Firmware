#include "pump.h"

static int pump_speed = 0;
static int pump_init = 0;

//*************************************************************************************************
//  PumpInit()
//*************************************************************************************************
//! @brief               Initialize pump simulation
//! @details             Enables the pump module and clears the pump speed.
//!
//! @return              return initialization state
//*************************************************************************************************
int PumpInit(void)
{
    pump_init = 1;
    pump_speed = 0;

    return pump_init;
}

//*************************************************************************************************
//  IsPumpInitialized()
//*************************************************************************************************
//! @brief               Get pump initialization state
//! @details
//!
//! @return              return pump initialization state
//*************************************************************************************************
int IsPumpInitialized(void)
{
    return pump_init;
}

//*************************************************************************************************
//  GetPumpSpeed()
//*************************************************************************************************
//! @brief               Get current pump speed
//! @details
//!
//! @return              return current pump speed
//*************************************************************************************************
int GetPumpSpeed(void)
{
    return pump_speed;
}

//*************************************************************************************************
//  SetPumpSpeed()
//*************************************************************************************************
//! @brief               Set current pump speed
//! @details             Pump speed is only updated if the pump module has been initialized.
//!
//! @param[in]  val:     pump speed command value
//!
//*************************************************************************************************
void SetPumpSpeed(int val)
{
    if (!pump_init)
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

    pump_speed = val;
}