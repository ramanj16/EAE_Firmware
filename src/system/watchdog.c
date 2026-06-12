#include "watchdog.h"

static int watchdog_enabled = 0;   // disabled at start
static int watchdog_kicked  = 0;

//*************************************************************************************************
//  InitWatchdog()
//*************************************************************************************************
//! @brief               Initialize watchdog simulation
//! @details             Enables the watchdog and clears the kick flag.
//!
//*************************************************************************************************
void InitWatchdog(void)
{
    watchdog_enabled = 1;
    watchdog_kicked = 0;
}

//*************************************************************************************************
//  KickWatchdog()
//*************************************************************************************************
//! @brief               Service the watchdog simulation
//! @details             Sets the watchdog kick flag if the watchdog has been enabled.
//!
//*************************************************************************************************
void KickWatchdog(void)
{
    if (watchdog_enabled)
    {
        // simulation of watchdog service
        watchdog_kicked = 1;
    }
}

//*************************************************************************************************
//  IsWatchdogEnabled()
//*************************************************************************************************
//! @brief               Get watchdog enabled state
//! @details
//!
//! @return              return watchdog enabled state
//*************************************************************************************************
int IsWatchdogEnabled(void)
{
    return watchdog_enabled;
}

//*************************************************************************************************
//  WasWatchdogKicked()
//*************************************************************************************************
//! @brief               Check whether watchdog was kicked
//! @details
//!
//! @return              return watchdog kick flag
//*************************************************************************************************
int WasWatchdogKicked(void)
{
    return watchdog_kicked;
}

//*************************************************************************************************
//  ClearWatchdogKick()
//*************************************************************************************************
//! @brief               Clear watchdog kick flag
//! @details             Resets the simulated watchdog service flag.
//!
//*************************************************************************************************
void ClearWatchdogKick(void)
{
    watchdog_kicked = 0;
}