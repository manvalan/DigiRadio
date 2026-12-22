// uses-cert: stamp-file GOLD 8460-69B7-90AA-8487
/// @file
/// Host tests of the following port over its box.

#include <gtest/gtest.h>

#include "../radio_core/fake_af_store.hpp"
#include "../radio_core/service_fakes.hpp"
#include "radio_api/af_follow_adapter.hpp"

namespace {

// uses-cert: stamp GOLD 0084-5672-7947-F094
struct Rig {
    radio_test::FakeAfStore store;
    radio::AfControlBox box{store};
    radio_test::FakeAnalog analog;
    radio_api::AfFollowAdapter adapter{box, analog};

    /// Turns the following on.
    // uses-cert: stamp GOLD 2332-7CB7-9803-1CF2
    std::expected<void, api::PortFailure> enable()
    {
        return adapter.apply({api::AfFollow::Enabled, {}});
    }
};

// uses-cert: stamp GOLD 6456-D918-678B-1650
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

// uses-cert: stamp GOLD 9C19-08C2-57D2-6215
TEST(AfFollowAdapter, KeepsTheIntervalOfTheReturn)
{
    Rig rig;
    const auto longest = api::DabReturnInterval::fixed(
        api::DabReturnRange::kMax);

    ASSERT_TRUE(rig.adapter.apply({{}, longest}));

    EXPECT_EQ(rig.adapter.stats()->back.interval, longest);
    EXPECT_EQ(rig.adapter.stats()->follow, api::AfFollow::Disabled);
}

// uses-cert: stamp GOLD F291-69DC-6C2B-1C45
TEST(AfFollowAdapter, AFailedWriteIsAStoreFailure)
{
    Rig rig;
    rig.store.broken = true;

    EXPECT_EQ(rig.enable().error(), api::PortFailure::StoreFailed);
    EXPECT_EQ(rig.adapter.stats()->follow, api::AfFollow::Disabled);
}

// uses-cert: stamp GOLD 544D-1C2F-96B9-F2AB
TEST(AfFollowAdapter, AnswersAnalogOffWithTheSupplyOff)
{
    Rig rig;
    rig.analog.on = false;

    EXPECT_EQ(rig.enable().error(), api::PortFailure::AnalogOff);
    EXPECT_EQ(rig.adapter.stats().error(), api::PortFailure::AnalogOff);
}

}  // namespace
