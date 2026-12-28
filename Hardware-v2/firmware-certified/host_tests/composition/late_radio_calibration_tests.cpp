// uses-cert: stamp-file GOLD 4C96-D6AA-33D0-5096
/// @file
/// LateRadioCalibration before and after the radio is attached.
#include <gtest/gtest.h>

#include "api/long_constants.hpp"
#include "composition/late_radio_calibration.hpp"
#include "fake_radio_calibration.hpp"

/// xtal-calibrate is composed before the radio exists: it touches nothing.
// uses-cert: stamp GOLD 730B-6815-BBA2-F06C
TEST(LateRadioCalibration, EveryCallIsUnavailableBeforeTheRadioExists)
{
    composition::LateRadioCalibration port;

    EXPECT_EQ(port.saveAntennaCap({}).error(),
              api::PortFailure::Unavailable);
    EXPECT_EQ(port.measureCrystal({}, api::kXtalMeasureDeadline).error(),
              api::CalibrationFailure::Unavailable);
    EXPECT_EQ(port.applyCrystal(api_test::proposedChange(),
                                api::kXtalCalibrateDeadline)
                  .error(),
              api::CalibrationFailure::Unavailable);
}

/// After the start every call goes to the port of the radio stack.
// uses-cert: stamp GOLD 1291-D4B0-21F6-1E82
TEST(LateRadioCalibration, EveryCallGoesToTheAttachedPort)
{
    api_test::FakeRadioCalibration real;
    composition::LateRadioCalibration port;
    port.attach(real);

    EXPECT_TRUE(port.saveAntennaCap({}));
    EXPECT_TRUE(port.measureCrystal({}, api::kXtalMeasureDeadline));
    EXPECT_TRUE(port.applyCrystal(api_test::proposedChange(),
                                  api::kXtalCalibrateDeadline));
    EXPECT_EQ(real.saved.size(), 1U);
    EXPECT_EQ(real.measures.requests.size(), 1U);
    EXPECT_EQ(real.applies.deadlines,
              std::vector{api::kXtalCalibrateDeadline});
}
