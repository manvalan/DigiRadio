// uses-cert: stamp-file GOLD 1049-8E8F-ECFC-F278
/// @file
/// Host tests of the following port over its box.

#include <gtest/gtest.h>

#include "../radio_core/fake_af_store.hpp"
#include "../radio_core/service_fakes.hpp"
#include "radio_api/af_follow_adapter.hpp"

namespace {

// uses-cert: stamp GOLD 14B7-8B0C-B636-D984
struct Rig {
    radio_test::FakeAfStore store;
    radio::AfControlBox box{store};
    radio_test::FakeAnalog analog;
    radio_api::AfFollowAdapter adapter{box, analog};

    /// Turns the following on.
    // uses-cert: stamp GOLD 229C-CE84-97FE-DE95
    std::expected<void, api::PortFailure> enable()
    {
        return adapter.apply({api::AfFollow::Enabled, {}});
    }
};

// uses-cert: stamp GOLD 26EC-54F6-FDD9-F6E0
TEST(AfFollowAdapter, AppliesAndReadsBack)
{
    Rig rig;

    ASSERT_TRUE(rig.enable());

    const auto view = rig.adapter.stats();
    ASSERT_TRUE(view);
    EXPECT_EQ(view->follow, api::AfFollow::Enabled);
    EXPECT_EQ(rig.box.settings().follow, radio::AfFollow::Enabled);
    EXPECT_EQ(view->fm.hunts, 0U);
    EXPECT_FALSE(view->last.has_value());
}

// uses-cert: stamp GOLD 9C52-7BF3-5758-0BC1
TEST(AfFollowAdapter, KeepsTheIntervalOfTheReturn)
{
    Rig rig;
    const auto longest = api::DabReturnInterval::fixed(
        api::DabReturnRange::kMax);

    ASSERT_TRUE(rig.adapter.apply({{}, longest}));

    EXPECT_EQ(rig.adapter.stats()->back.interval, longest);
    EXPECT_EQ(rig.adapter.stats()->follow, api::AfFollow::Disabled);
}

// uses-cert: stamp GOLD B002-97AD-67E8-2162
TEST(AfFollowAdapter, AFailedWriteIsAStoreFailure)
{
    Rig rig;
    rig.store.broken = true;

    EXPECT_EQ(rig.enable().error(), api::PortFailure::StoreFailed);
    EXPECT_EQ(rig.adapter.stats()->follow, api::AfFollow::Disabled);
}

// uses-cert: stamp GOLD CEFD-4043-7E65-A8B2
TEST(AfFollowAdapter, AnswersAnalogOffWithTheSupplyOff)
{
    Rig rig;
    rig.analog.on = false;

    EXPECT_EQ(rig.enable().error(), api::PortFailure::AnalogOff);
    EXPECT_EQ(rig.adapter.stats().error(), api::PortFailure::AnalogOff);
}

}  // namespace
