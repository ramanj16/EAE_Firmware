#include "power_input.h"

static bool power_input = false;   // disabled at start

//*************************************************************************************************
//  EnablePowerInput()
//*************************************************************************************************
//! @brief               Enable power input simulation
//! @details             Sets the simulated power input state to enabled.
//!
//*************************************************************************************************
void EnablePowerInput(void)
{
    power_input = true;
}

//*************************************************************************************************
//  DisablePowerInput()
//*************************************************************************************************
//! @brief               Disable power input simulation
//! @details             Sets the simulated power input state to disabled.
//!
//*************************************************************************************************
void DisablePowerInput(void)
{
    power_input = false;
}

//*************************************************************************************************
//  IsPowerInputEnabled()
//*************************************************************************************************
//! @brief               Get power input state
//! @details
//!
//! @return              return current power input state
//*************************************************************************************************
bool IsPowerInputEnabled(void)
{
    return power_input;
}
