// uses-cert: stamp-file GOLD 5823-C997-DB0F-7990
/// @file
/// Characterization of the DAB list the radio task publishes, while a scan
/// reads an ensemble and after LoadServices.

#include <array>
#include <optional>

#include <gtest/gtest.h>

#include "dab_task_rig.hpp"

namespace {

namespace command = radio::command;
using radio_shell_test::DabTaskRig;

/// Steps the scan to its end; the first list published on the way.
// uses-cert: stamp GOLD 17DB-B519-6F04-DC14
std::optional<radio::ServiceList> firstPublished(DabTaskRig& rig)
{
    std::optional<radio::ServiceList> seen;
    for (std::size_t turn = 0;
         turn < radio_test::kMostTurns && rig.scanning(); ++turn) {
        rig.task.step();
        if (!seen) {
            seen = rig.boxes.lists.catalog();
        }
    }
    return seen;
}

/// The services the scan listed.
// uses-cert: stamp GOLD 3B1F-9C3B-D050-A5B6
std::size_t scanned(const DabTaskRig& rig)
{
    std::array<std::optional<radio::FoundDab>, radio::kScanDabCapacity>
        out{};
    return rig.radio.seams.scans.box.copyDab(0, out);
}

// uses-cert: stamp GOLD B736-D980-17D7-6523
TEST(RadioTaskList, PublishesTheEnsembleTheScanReads)
{
    DabTaskRig rig;
    ASSERT_TRUE(rig.call(command::StartScan{radio_shell_test::kFullDabScan}));

    const auto seen = firstPublished(rig);

    EXPECT_FALSE(rig.scanning());
    radio_shell_test::expectEnsemble(seen);
    EXPECT_EQ(scanned(rig), radio_test::kFullServices);
}

// uses-cert: stamp GOLD ABA7-9064-D890-2A1F
TEST(RadioTaskList, PublishesTheServicesItLoads)
{
    DabTaskRig rig;
    const auto channel =
        *radio::DabChannel::fromIndex(radio_test::kFirstChannel);
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Dab}));
    ASSERT_TRUE(rig.call(
        command::TuneDab{channel, radio::TuneOrigin::Person}));

    ASSERT_TRUE(rig.call(command::LoadServices{}));

    radio_shell_test::expectEnsemble(rig.boxes.lists.catalog());
}

}  // namespace
