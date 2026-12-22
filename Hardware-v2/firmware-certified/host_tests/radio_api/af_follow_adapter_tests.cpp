// uses-cert: stamp-file GOLD CF4D-36DB-A64D-B4A4
/// @file
/// Host tests of the following port over its box.

#include <gtest/gtest.h>

#include "../radio_core/fake_af_store.hpp"
#include "radio_api/af_follow_adapter.hpp"

namespace {

// uses-cert: stamp GOLD D031-2F69-A5E2-AF77
struct Rig {
    radio_test::FakeAfStore store;
    radio::AfControlBox box{store};
    radio_api::AfFollowAdapter adapter{box};

    // uses-cert: stamp GOLD DD60-9FEE-61A1-E52F
    api::PortFailure refusal()
    {
        return adapter.apply({radio::AfFollow::Enabled, {}}).error();
    }
};

// uses-cert: stamp GOLD D667-5235-6872-E38D
TEST(AfFollowAdapter, AppliesAndReadsBack)
{
    Rig rig;

    ASSERT_TRUE(rig.adapter.apply({radio::AfFollow::Enabled, {}}));

    const auto view = rig.adapter.view();
    ASSERT_TRUE(view);
    EXPECT_EQ(view->settings.follow, radio::AfFollow::Enabled);
    EXPECT_EQ(view->stats.counters.hunts, 0U);
}

// uses-cert: stamp GOLD AA5C-E205-50BF-30F5
TEST(AfFollowAdapter, AFailedWriteIsAStoreFailure)
{
    Rig rig;
    rig.store.broken = true;

    EXPECT_EQ(rig.refusal(), api::PortFailure::StoreFailed);
    EXPECT_EQ(rig.adapter.view()->settings.follow,
              radio::AfFollow::Disabled);
}

}  // namespace
