#include "scheduler.h"

static SchedulerFlags scheduler_flags = {0};
static unsigned long scheduler_tick_count = 0UL;

//*************************************************************************************************
//  SchedulerInit()
//*************************************************************************************************
//! @brief               Initialize scheduler simulation
//! @details             Clears all scheduler flags and resets the internal tick counter.
//!
//*************************************************************************************************
void SchedulerInit(void)
{
    scheduler_flags.control_timer_50ms_flag = 0;
    scheduler_flags.logging_timer_100ms_flag = 0;
    scheduler_flags.service_timer_250ms_flag = 0;
    scheduler_tick_count = 0UL;
}

//*************************************************************************************************
//  SchedulerOn50msTick()
//*************************************************************************************************
//! @brief               Update scheduler on each 50 ms tick
//! @details             Increments the scheduler tick count and sets the periodic
//!                      task flags for 50 ms, 100 ms, and 250 ms tasks.
//!
//*************************************************************************************************
void SchedulerOn50msTick(void)
{
    scheduler_tick_count++;

    scheduler_flags.control_timer_50ms_flag = 1;

    if ((scheduler_tick_count % 2UL) == 0UL)
    {
        scheduler_flags.logging_timer_100ms_flag = 1;
    }

    if ((scheduler_tick_count % 5UL) == 0UL)
    {
        scheduler_flags.service_timer_250ms_flag = 1;
    }
}

//*************************************************************************************************
//  SchedulerClearAllFlags()
//*************************************************************************************************
//! @brief               Clear all scheduler task flags
//! @details
//!
//*************************************************************************************************
void SchedulerClearAllFlags(void)
{
    scheduler_flags.control_timer_50ms_flag = 0;
    scheduler_flags.logging_timer_100ms_flag = 0;
    scheduler_flags.service_timer_250ms_flag = 0;
}

//*************************************************************************************************
//  IsControlTimer50msExpired()
//*************************************************************************************************
//! @brief               Check 50 ms control task flag
//! @details
//!
//! @return              return control task flag state
//*************************************************************************************************
int IsControlTimer50msExpired(void)
{
    return scheduler_flags.control_timer_50ms_flag;
}

//*************************************************************************************************
//  IsLoggingTimer100msExpired()
//*************************************************************************************************
//! @brief               Check 100 ms logging task flag
//! @details
//!
//! @return              return logging task flag state
//*************************************************************************************************
int IsLoggingTimer100msExpired(void)
{
    return scheduler_flags.logging_timer_100ms_flag;
}

//*************************************************************************************************
//  IsServiceTimer250msExpired()
//*************************************************************************************************
//! @brief               Check 250 ms service task flag
//! @details
//!
//! @return              return service task flag state
//*************************************************************************************************
int IsServiceTimer250msExpired(void)
{
    return scheduler_flags.service_timer_250ms_flag;
}

//*************************************************************************************************
//  ClearControlTimer50msFlag()
//*************************************************************************************************
//! @brief               Clear 50 ms control task flag
//! @details
//!
//*************************************************************************************************
void ClearControlTimer50msFlag(void)
{
    scheduler_flags.control_timer_50ms_flag = 0;
}

//*************************************************************************************************
//  ClearLoggingTimer100msFlag()
//*************************************************************************************************
//! @brief               Clear 100 ms logging task flag
//! @details
//!
//*************************************************************************************************
void ClearLoggingTimer100msFlag(void)
{
    scheduler_flags.logging_timer_100ms_flag = 0;
}

//*************************************************************************************************
//  ClearServiceTimer250msFlag()
//*************************************************************************************************
//! @brief               Clear 250 ms service task flag
//! @details
//!
//*************************************************************************************************
void ClearServiceTimer250msFlag(void)
{
    scheduler_flags.service_timer_250ms_flag = 0;
}