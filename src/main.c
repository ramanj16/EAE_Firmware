#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "app.h"
#include "state_machine.h"
#include "power_input.h"
#include "temp_sensor.h"
#include "pump.h"
#include "fan.h"
#include "timer.h"
#include "scheduler.h"

#define TEST_TIMEOUT_MS   120000UL
#define LOOP_PERIOD_MS    50UL
#define PRINT_PERIOD_MS   250UL
#define PRINT_LOOP_DIV    (PRINT_PERIOD_MS / LOOP_PERIOD_MS)

typedef struct
{
    float init_temp_c;
    float target_temp_c;
    float kp;
    float ki;
    float kd;
} TestArgs;

//*************************************************************************************************
//  StateToString()
//*************************************************************************************************
//! @brief               Convert application state to printable string
//! @details
//!
//! @param[in]  state:   application state value
//!
//! @return              return string representation of state
//*************************************************************************************************
static const char *StateToString(AppState state)
{
    switch (state)
    {
        case IDLE:
            return "IDLE";

        case INIT:
            return "INIT";

        case RUN:
            return "RUN";

        case ERROR_STATE:
            return "ERROR_STATE";

        case RESET:
            return "RESET";

        default:
            return "UNKNOWN";
    }
}

//*************************************************************************************************
//  ParseArgs()
//*************************************************************************************************
//! @brief                    Parse command-line arguments
//! @details                  Reads test input parameters from argv.
//!
//! @param[in]      argc:     argument count
//! @param[in]      argv:     argument value array
//! @param[in,out]  args:     parsed test argument structure
//!
//! @return                   return 1 on success, otherwise 0
//*************************************************************************************************
static int ParseArgs(int argc, char *argv[], TestArgs *args)
{
    if ((argc != 6) || (args == NULL))
    {
        return 0;
    }

    args->init_temp_c = (float)atof(argv[1]);
    args->target_temp_c = (float)atof(argv[2]);
    args->kp = (float)atof(argv[3]);
    args->ki = (float)atof(argv[4]);
    args->kd = (float)atof(argv[5]);

    return 1;
}

//*************************************************************************************************
//  PrintUsage()
//*************************************************************************************************
//! @brief                   Print command-line usage message
//! @details
//!
//! @param[in]  app_name:    application executable name
//!
//*************************************************************************************************
static void PrintUsage(const char *app_name)
{
    printf("Usage: %s <init_temp> <target_temp> <kp> <ki> <kd>\n", app_name);
}

//*************************************************************************************************
//  PrintTestBanner()
//*************************************************************************************************
//! @brief                  Print test configuration banner
//! @details
//!
//! @param[in]  args:       parsed test argument structure
//!
//*************************************************************************************************
static void PrintTestBanner(const TestArgs *args)
{
    if (args == NULL)
    {
        return;
    }

    printf("======================================================\n");
    printf("Starting test\n");
    printf("  init_temp  = %.2f C\n", args->init_temp_c);
    printf("  target     = %.2f C\n", args->target_temp_c);
    printf("  kp         = %.2f\n", args->kp);
    printf("  ki         = %.2f\n", args->ki);
    printf("  kd         = %.2f (currently unused)\n", args->kd);
    printf("======================================================\n");
}

//*************************************************************************************************
//  Sleep50ms()
//*************************************************************************************************
//! @brief               Delay main loop by 50 ms
//! @details             Uses nanosleep() to simulate a 50 ms loop period.
//!
//*************************************************************************************************
static void Sleep50ms(void)
{
    struct timespec req;

    // timespec uses seconds + nanoseconds
    // this delay uses 0 whole seconds
    req.tv_sec = 0;

    // remaining delay = 50 ms = 50,000,000 ns
    req.tv_nsec = 50L * 1000L * 1000L;

    nanosleep(&req, NULL);
}

//*************************************************************************************************
//  PrintStateChange()
//*************************************************************************************************
//! @brief                           Print state transition message
//! @details                         Prints state change only when current state differs
//!                                  from previously recorded state.
//!
//! @param[in]      current_state:   current application state
//! @param[in,out]  previous_state:  previously printed state
//!
//*************************************************************************************************
static void PrintStateChange(AppState current_state, AppState *previous_state)
{
    if (previous_state == NULL)
    {
        return;
    }

    if (current_state != *previous_state)
    {
        printf("\nSTATE CHANGE: %s\n", StateToString(current_state));
        *previous_state = current_state;
    }
}

//*************************************************************************************************
//  PrintStatus()
//*************************************************************************************************
//! @brief               Print current controller status line
//! @details             Prints current time, state, temperature, demand, and actuator outputs.
//!
//*************************************************************************************************
static void PrintStatus(void)
{
    printf("time=%6lu ms | state=%-11s | temp=%3d C | demand=%3d | pump=%3d | fan=%3d\n",
           GetTimerTimeMs(),
           StateToString(GetState()),
           GetTempSensor(),
           GetCoolingDemand(),
           GetPumpSpeed(),
           GetFanSpeed());
}

//*************************************************************************************************
//  main()
//*************************************************************************************************
//! @brief                   Application entry point
//! @details                 Parses command-line arguments, initializes the application,
//!                           runs the 50 ms simulated loop, prints runtime status, and
//!                           reports pass / fail result at the end of the test.
//!
//! @param[in]  argc:        argument count
//! @param[in]  argv:        argument value array
//!
//! @return                  return 0 on test pass, otherwise non-zero
//*************************************************************************************************
int main(int argc, char *argv[])
{
    TestArgs args;
    unsigned long loop_count = 0UL;
    unsigned long start_time_ms = 0UL;
    AppState previous_state = (AppState)(-1);

    // parse command-line test inputs
    if (!ParseArgs(argc, argv, &args))
    {
        PrintUsage(argv[0]);
        return -1;
    }

    // initialize application modules and runtime state
    if (!AppInit())
    {
        printf("AppInit failed\n");
        return -1;
    }

    // store test configuration in the state-machine / control layer
    ConfigureClosedLoopTest(args.init_temp_c,
                            args.target_temp_c,
                            args.kp,
                            args.ki,
                            args.kd);

    // print test setup banner before starting the control loop
    PrintTestBanner(&args);

    // enable power input so the state machine can leave IDLE and start the test
    EnablePowerInput();

    while (1)
    {
        // simulate one 50 ms application loop period
        Sleep50ms();

        // advance timer and scheduler timing base
        TimerTick50ms();
        SchedulerOn50msTick();

        // execute one application / state-machine step
        AppStep();

        // capture the loop start time after the first loop iteration begins
        if (loop_count == 0UL)
        {
            start_time_ms = GetTimerTimeMs();
        }

        // print state transition message only when state changes
        PrintStateChange(GetState(), &previous_state);

        // print runtime status periodically every 250 ms
        if ((loop_count % PRINT_LOOP_DIV) == 0UL)
        {
            PrintStatus();
        }

        // fail immediately if the state machine enters ERROR_STATE
        if (GetState() == ERROR_STATE)
        {
            printf("\nTEST FAIL: entered ERROR_STATE at %lu ms\n", GetTimerTimeMs());
            AppDeInit();
            return 1;
        }

        // if test-completion logic says the test is done,
        // report either PASS or FAIL and exit
        if (IsTestComplete())
        {
            if (DidTestPass())
            {
                printf("\nTEST PASS: settled at %lu ms | final_temp=%d C\n",
                       GetTestSettleTimeMs(),
                       GetTempSensor());
                AppDeInit();
                return 0;
            }

            printf("\nTEST FAIL: test complete without pass\n");
            AppDeInit();
            return 1;
        }

        // fail if the controller does not settle within the allowed timeout
        if ((GetTimerTimeMs() - start_time_ms) >= TEST_TIMEOUT_MS)
        {
            printf("\nTEST FAIL: timeout at %lu ms | final_temp=%d C\n",
                   GetTimerTimeMs(),
                   GetTempSensor());
            AppDeInit();
            return 1;
        }

        // move to the next loop iteration
        loop_count++;
    }
}