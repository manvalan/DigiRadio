// uses-cert: stamp-file GOLD 4658-35FA-0ED9-0A6A
/// @file
/// LateCrystalJob before and after the radio is attached.
#include <gtest/gtest.h>

#include "composition/late_crystal_job.hpp"
#include "fake_crystal_job.hpp"

// uses-cert: stamp GOLD 9224-F2E4-565B-7A12
TEST(LateCrystalJob, EveryCallIsUnavailableBeforeTheRadioExists)
{
    composition::LateCrystalJob job;
    const auto unavailable = api::JobFailure::Unavailable;

    EXPECT_EQ(job.snapshot().error(), unavailable);
    EXPECT_EQ(job.start({}).error(), unavailable);
    EXPECT_EQ(job.cancel().error(), unavailable);
    EXPECT_EQ(job.factory().error(), unavailable);
}

// uses-cert: stamp GOLD 41C2-52CF-85B4-A51C
TEST(LateCrystalJob, EveryCallGoesToTheAttachedJob)
{
    api_test::FakeCrystalJob real;
    real.view.state = api::CrystalJobState::Running;
    composition::LateCrystalJob job;
    job.attach(real);

    EXPECT_EQ(job.snapshot()->state, api::CrystalJobState::Running);
    EXPECT_TRUE(job.start({}));
    EXPECT_TRUE(job.cancel());
    EXPECT_EQ(job.factory()->origin, api::CrystalOriginView::Eeprom);
    EXPECT_EQ(real.count(api_test::CrystalCall::Start), 1U);
    EXPECT_EQ(real.count(api_test::CrystalCall::Cancel), 1U);
    EXPECT_EQ(real.count(api_test::CrystalCall::Factory), 1U);
}
