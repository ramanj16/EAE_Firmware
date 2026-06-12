#ifndef CONFIG_H
#define CONFIG_H

/* --------------------------------------------------------- */
/* State machine / safety configuration                      */
/* --------------------------------------------------------- */
#define MIN_VALID_POWER_COUNTS    3
#define SAFE_RESTART_TEMP         45
#define MAX_ALLOWED_TEMP          80

/* --------------------------------------------------------- */
/* Actuator limits                                           */
/* --------------------------------------------------------- */
#define MAX_FAN_SPEED             100
#define MAX_PUMP_SPEED            100

/* --------------------------------------------------------- */
/* Temperature / control targets                             */
/* --------------------------------------------------------- */
#define TARGET_TEMPERATURE_C      25
#define AMBIENT_TEMPERATURE_C     20

/* --------------------------------------------------------- */
/* Cooling control mapping                                   */
/* --------------------------------------------------------- */
#define COOLING_DEMAND_MIN             0
#define COOLING_DEMAND_MAX             100

#define PUMP_MIN_RUN_DEFAULT           20
#define PUMP_MID_DEFAULT               60
#define PUMP_MAX_DEFAULT               100

#define FAN_MIN_DEFAULT                0
#define FAN_MIN_RUN_DEFAULT            25
#define FAN_MAX_DEFAULT                100
#define FAN_ENABLE_THRESHOLD_DEFAULT   30

/* --------------------------------------------------------- */
/* PI controller defaults                                    */
/* --------------------------------------------------------- */
#define PI_KP_DEFAULT             2.0f
#define PI_KI_DEFAULT             0.5f
#define CONTROL_PERIOD_SEC        0.05f
#define CONTROL_OUTPUT_MIN        0.0f
#define CONTROL_OUTPUT_MAX        100.0f

/* --------------------------------------------------------- */
/* Closed-loop thermal plant model                           */
/* --------------------------------------------------------- */
#define THERMAL_CAPACITANCE_DEFAULT    8.0f
#define PASSIVE_COOLING_GAIN_DEFAULT   0.20f
#define ACTIVE_COOLING_GAIN_DEFAULT    6.00f
#define POWER_LOSS_DEFAULT             4.0f

/* --------------------------------------------------------- */
/* Test completion / settling criteria                       */
/* --------------------------------------------------------- */
#define SETTLE_BAND_C             0.5f
#define SETTLE_HOLD_TIME_MS       2000UL



#endif