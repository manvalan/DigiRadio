// uses-cert: stamp-file GOLD 893A-CAEC-1F71-544D
/// @file
/// Tests of the watch that says when the list may be read by another task.
#include <gtest/gtest.h>

#include <atomic>
#include <thread>

#include "services_compose/compose_rig.hpp"
#include "svc/station_constants.hpp"
#include "svc_shell/station_reloader.hpp"

namespace {

using svc::StationListCondition;

}  // namespace

/// Nothing is settled while every load fails; the first good one settles.
// uses-cert: stamp GOLD 0381-E5CC-2908-B06A
TEST(StationLoadWatch, SettlesOnlyWhenTheListIsNoLongerNotLoaded)
{
    compose_test::StoreRig rig;
    rig.kv.broken.insert(svc::kStationsKey);
    EXPECT_FALSE(rig.watch.load());
    EXPECT_FALSE(rig.watch.settled());

    rig.kv.broken.clear();
    EXPECT_TRUE(rig.watch.load());
    EXPECT_TRUE(rig.watch.settled());
    EXPECT_EQ(rig.watch.condition(), StationListCondition::Loaded);
}

/// A damaged list settles too: the reloader never touches it again.
// uses-cert: stamp GOLD 4099-C99C-7A76-A378
TEST(StationLoadWatch, SettlesOnAnUnreadableList)
{
    compose_test::StoreRig rig;
    rig.kv.values.state().values[svc::kStationsKey] = {1};

    EXPECT_FALSE(rig.watch.load());
    EXPECT_TRUE(rig.watch.settled());
}

/// Once settled, another task may read the list the services task loaded.
// uses-cert: stamp GOLD 3AA8-83F6-48CE-63E5
TEST(StationLoadWatch, PublishesTheListToAnotherTask)
{
    compose_test::StoreRig rig;
    svc_shell::StationReloader reloader{rig.watch};
    std::thread services([&] {
        reloader.tick(core::Instant<core::ms>{core::Delay<core::ms>{0}});
    });

    while (!rig.watch.settled()) {
        std::this_thread::yield();
    }
    EXPECT_TRUE(rig.stations.list().empty());
    services.join();
}
