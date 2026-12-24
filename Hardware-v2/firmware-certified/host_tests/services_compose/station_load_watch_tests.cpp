// uses-cert: stamp-file GOLD 59FE-7B4C-93F7-0C2C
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
// uses-cert: stamp GOLD 556E-F98A-A35B-2C78
TEST(StationLoadWatch, SettlesOnlyWhenTheListIsNoLongerNotLoaded)
{
    compose_test::StoreRig rig;
    rig.kv.broken.insert(svc::StoreKey::Stations);
    EXPECT_FALSE(rig.watch.load());
    EXPECT_FALSE(rig.watch.settled());

    rig.kv.broken.clear();
    EXPECT_TRUE(rig.watch.load());
    EXPECT_TRUE(rig.watch.settled());
    EXPECT_EQ(rig.watch.condition(), StationListCondition::Loaded);
}

/// A damaged list settles too: the reloader never touches it again.
// uses-cert: stamp GOLD 1827-B94C-D1B9-9BE4
TEST(StationLoadWatch, SettlesOnAnUnreadableList)
{
    compose_test::StoreRig rig;
    rig.kv.values.state().values[svc::StoreKey::Stations] = {1};

    EXPECT_FALSE(rig.watch.load());
    EXPECT_TRUE(rig.watch.settled());
}

/// Once settled, another task may read the list the services task loaded.
// uses-cert: stamp GOLD C04C-9601-BE74-3C0F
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
