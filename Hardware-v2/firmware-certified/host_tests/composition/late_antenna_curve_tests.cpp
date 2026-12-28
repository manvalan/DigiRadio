// uses-cert: stamp-file GOLD 8E3D-C436-0642-D24E
/// @file
/// LateAntennaCurve before and after the radio is attached.
#include <gtest/gtest.h>

#include "composition/late_antenna_curve.hpp"
#include "fake_antenna_curve.hpp"

// uses-cert: stamp GOLD 6B8B-8AC9-B9D3-6CDE
TEST(LateAntennaCurve, EveryCallIsUnavailableBeforeTheRadioExists)
{
    composition::LateAntennaCurve curve;
    const auto unavailable = api::JobFailure::Unavailable;

    EXPECT_EQ(curve.snapshot().error(), unavailable);
    EXPECT_EQ(curve.start({}).error(), unavailable);
    EXPECT_EQ(curve.cancel().error(), unavailable);
    EXPECT_EQ(curve.apply().error(), unavailable);
    EXPECT_EQ(curve.factory().error(), unavailable);
}

// uses-cert: stamp GOLD 7689-C7D7-6936-D5EE
TEST(LateAntennaCurve, EveryCallGoesToTheAttachedCurve)
{
    api_test::FakeAntennaCurve real;
    real.view.state = api::CurveJobState::Running;
    composition::LateAntennaCurve curve;
    curve.attach(real);

    EXPECT_EQ(curve.snapshot()->state, api::CurveJobState::Running);
    EXPECT_TRUE(curve.start({}));
    EXPECT_TRUE(curve.cancel());
    EXPECT_EQ(curve.apply()->origin, api::VaractorOriginView::Nvs);
    EXPECT_EQ(curve.factory()->origin, api::VaractorOriginView::Factory);
    EXPECT_EQ(real.count(api_test::CurveCall::Start), 1U);
    EXPECT_EQ(real.count(api_test::CurveCall::Cancel), 1U);
}
