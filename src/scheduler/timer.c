#include "timer.h"

static unsigned long timer_tick_50ms_count = 0UL;

//*************************************************************************************************
//  TimerInit()
//*************************************************************************************************
//! @brief               Initialize timer simulation
//! @details             Clears the internal 50 ms tick counter.
//!
//*************************************************************************************************
void TimerInit(void)
{
    timer_tick_50ms_count = 0UL;
}

//*************************************************************************************************
//  TimerTick50ms()
//*************************************************************************************************
//! @brief               Advance timer by one 50 ms tick
//! @details             Increments the internal simulation tick counter.
//!
//*************************************************************************************************
void TimerTick50ms(void)
{
    timer_tick_50ms_count++;
}

//*************************************************************************************************
//  GetTimerTick50msCount()
//*************************************************************************************************
//! @brief               Get 50 ms tick count
//! @details
//!
//! @return              return number of elapsed 50 ms timer ticks
//*************************************************************************************************
unsigned long GetTimerTick50msCount(void)
{
    return timer_tick_50ms_count;
}

//*************************************************************************************************
//  GetTimerTimeMs()
//*************************************************************************************************
//! @brief               Get elapsed simulated time in milliseconds
//! @details             Converts the internal 50 ms tick count to milliseconds.
//!
//! @return              return elapsed time in milliseconds
//*************************************************************************************************
unsigned long GetTimerTimeMs(void)
{
    return timer_tick_50ms_count * 50UL;
}