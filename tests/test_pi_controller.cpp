#include <gtest/gtest.h>

extern "C" {
#include "pi_controller.h"
}

//*************************************************************************************************
//  PIControllerTest.InitFailsOnNull
//*************************************************************************************************
//! @brief               Verify PI controller init fails on null pointer
//! @details             Confirms that PIController_Init returns failure when the
//!                      controller pointer is null.
//!
//*************************************************************************************************
TEST(PIControllerTest, InitFailsOnNull)
{
    EXPECT_EQ(PIController_Init(nullptr, 1.0f, 1.0f, 0.05f, 0.0f, 100.0f, 0.0f), 0);
}

//*************************************************************************************************
//  PIControllerTest.InitClampsInitialOutput
//*************************************************************************************************
//! @brief               Verify initial output clamping during init
//! @details             Confirms that the initial output is clamped to the
//!                      configured controller output limits.
//!
//*************************************************************************************************
TEST(PIControllerTest, InitClampsInitialOutput)
{
    PIController controller;

    ASSERT_EQ(PIController_Init(&controller, 2.0f, 1.0f, 0.05f, 0.0f, 100.0f, 150.0f), 1);
    EXPECT_FLOAT_EQ(controller.output, 100.0f);
}

//*************************************************************************************************
//  PIControllerTest.UpdateReturnsZeroWhenNotInitialized
//*************************************************************************************************
//! @brief               Verify update behavior before initialization
//! @details             Confirms that PIController_Update returns zero when the
//!                      controller has not been initialized.
//!
//*************************************************************************************************
TEST(PIControllerTest, UpdateReturnsZeroWhenNotInitialized)
{
    PIController controller = {};
    EXPECT_EQ(PIController_Update(&controller, 30.0f, 25.0f), 0);
}

//*************************************************************************************************
//  PIControllerTest.PositiveErrorIncreasesOutput
//*************************************************************************************************
//! @brief               Verify positive error increases output
//! @details             Confirms that a positive measured-to-target temperature
//!                      error produces a positive controller output.
//!
//*************************************************************************************************
TEST(PIControllerTest, PositiveErrorIncreasesOutput)
{
    PIController controller;

    ASSERT_EQ(PIController_Init(&controller, 2.0f, 1.0f, 0.05f, 0.0f, 100.0f, 0.0f), 1);

    int output = PIController_Update(&controller, 30.0f, 25.0f);
    EXPECT_GT(output, 0);
}

//*************************************************************************************************
//  PIControllerTest.OutputClampsAtUpperLimit
//*************************************************************************************************
//! @brief               Verify output saturation at upper limit
//! @details             Confirms that the PI controller output is clamped to
//!                      the configured maximum value.
//!
//*************************************************************************************************
TEST(PIControllerTest, OutputClampsAtUpperLimit)
{
    PIController controller;

    ASSERT_EQ(PIController_Init(&controller, 100.0f, 50.0f, 0.05f, 0.0f, 100.0f, 0.0f), 1);

    int output = PIController_Update(&controller, 100.0f, 25.0f);
    EXPECT_EQ(output, 100);
}

//*************************************************************************************************
//  PIControllerTest.ResetRestoresOutput
//*************************************************************************************************
//! @brief               Verify reset restores controller state
//! @details             Confirms that PIController_Reset restores the output to
//!                      the requested value and clears the previous error.
//!
//*************************************************************************************************
TEST(PIControllerTest, ResetRestoresOutput)
{
    PIController controller;

    ASSERT_EQ(PIController_Init(&controller, 2.0f, 1.0f, 0.05f, 0.0f, 100.0f, 10.0f), 1);
    (void)PIController_Update(&controller, 40.0f, 25.0f);

    PIController_Reset(&controller, 5.0f);

    EXPECT_FLOAT_EQ(controller.output, 5.0f);
    EXPECT_FLOAT_EQ(controller.previous_error, 0.0f);
}