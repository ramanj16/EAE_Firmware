#include <gtest/gtest.h>

extern "C" {
#include "cooling_control.h"
}

//*************************************************************************************************
//  CoolingControlTest.ClampDemandWorks
//*************************************************************************************************
//! @brief               Verify cooling demand clamp behavior
//! @details             Checks that values below range clamp to minimum,
//!                      values in range remain unchanged, and values above
//!                      range clamp to maximum.
//!
//*************************************************************************************************
TEST(CoolingControlTest, ClampDemandWorks)
{
    EXPECT_EQ(CoolingControl_ClampDemand(-10), 0);
    EXPECT_EQ(CoolingControl_ClampDemand(50), 50);
    EXPECT_EQ(CoolingControl_ClampDemand(150), 100);
}

//*************************************************************************************************
//  CoolingControlTest.BelowFanThresholdKeepsFanOff
//*************************************************************************************************
//! @brief               Verify pump-first behavior below fan threshold
//! @details             Confirms that pump output becomes active while fan
//!                      output remains at minimum when demand is below the
//!                      fan enable threshold.
//!
//*************************************************************************************************
TEST(CoolingControlTest, BelowFanThresholdKeepsFanOff)
{
    CoolingControlConfig config;
    int pump = 0;
    int fan = 0;

    CoolingControl_InitDefaultConfig(&config);
    CoolingControl_MapDemandToActuators(10, &config, &pump, &fan);

    EXPECT_GT(pump, 0);
    EXPECT_EQ(fan, 0);
}

//*************************************************************************************************
//  CoolingControlTest.AboveFanThresholdEnablesFan
//*************************************************************************************************
//! @brief               Verify fan enable behavior above threshold
//! @details             Confirms that both pump and fan outputs become active
//!                      when cooling demand is above the fan enable threshold.
//!
//*************************************************************************************************
TEST(CoolingControlTest, AboveFanThresholdEnablesFan)
{
    CoolingControlConfig config;
    int pump = 0;
    int fan = 0;

    CoolingControl_InitDefaultConfig(&config);
    CoolingControl_MapDemandToActuators(80, &config, &pump, &fan);

    EXPECT_GT(pump, 0);
    EXPECT_GT(fan, 0);
}

//*************************************************************************************************
//  CoolingControlTest.SetMaxOutputsSetsBothToMax
//*************************************************************************************************
//! @brief               Verify maximum output helper
//! @details             Confirms that both pump and fan outputs are forced
//!                      to the maximum output value.
//!
//*************************************************************************************************
TEST(CoolingControlTest, SetMaxOutputsSetsBothToMax)
{
    int pump = 0;
    int fan = 0;

    CoolingControl_SetMaxOutputs(&pump, &fan);

    EXPECT_EQ(pump, 100);
    EXPECT_EQ(fan, 100);
}

//*************************************************************************************************
//  CoolingControlTest.SetMinOutputsUsesConfiguredMinimums
//*************************************************************************************************
//! @brief               Verify minimum output helper
//! @details             Confirms that configured minimum pump and fan outputs
//!                      are applied correctly.
//!
//*************************************************************************************************
TEST(CoolingControlTest, SetMinOutputsUsesConfiguredMinimums)
{
    CoolingControlConfig config;
    int pump = 0;
    int fan = 0;

    CoolingControl_InitDefaultConfig(&config);
    CoolingControl_SetMinOutputs(&config, &pump, &fan);

    EXPECT_EQ(pump, config.pump_min_run);
    EXPECT_EQ(fan, config.fan_min);
}