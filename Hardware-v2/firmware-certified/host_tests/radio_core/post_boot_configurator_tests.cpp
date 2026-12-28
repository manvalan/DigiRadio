// uses-cert: stamp-file GOLD FD1B-FD86-54EE-BA05
/// @file
/// Host tests of how the configurator waits and stops.

#include <gtest/gtest.h>

#include "factory_setup.hpp"
#include "boot_fakes.hpp"
#include "post_boot_rig.hpp"
#include "post_boot_test_constants.hpp"
#include "radio/post_boot_plan.hpp"

namespace {

using radio::Band;
using radio::RadioError;
using radio_test::ConfiguratorRig;

/// Checks the error, the frames sent and the property reported.
// uses-cert: stamp GOLD A95C-F740-2A48-E0A2
void expectStopAt(ConfiguratorRig& rig, std::size_t at, RadioError error)
{
    const auto outcome = rig.apply(Band::Fm);
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(outcome.error(), error);
    EXPECT_EQ(rig.writes().size(), at + 1);
    EXPECT_EQ(rig.setup.failedProperty(),
              radio::PostBootPlan::forBand(Band::Fm)[at].id());
}

/// A chip that takes `at` properties and then answers with this reply.
// uses-cert: stamp GOLD F5BE-3815-6B56-8A24
void expectStopOnReply(std::size_t at,
                       std::span<const std::uint8_t> reply,
                       RadioError error)
{
    ConfiguratorRig rig;
    if (at > 0) {
        rig.spi.addReply(radio_test::kReadyReply, at);
    }
    rig.spi.addReply(reply);
    expectStopAt(rig, at, error);
}

}  // namespace

/// Every property is one write of six bytes followed by a status read.
// uses-cert: stamp GOLD 0314-8076-8E0B-0816
TEST(PostBootConfigurator, SendsEachPropertyAndWaitsForCts)
{
    ConfiguratorRig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    ASSERT_TRUE(rig.apply(Band::Fm).has_value());
    const auto& transfers = rig.spi.transfers();
    ASSERT_EQ(transfers.size(), 2 * radio_test::kFmFrames.size());
    for (std::size_t i = 0; i < transfers.size(); i += 2) {
        EXPECT_EQ(transfers[i].wanted, 0);
        EXPECT_EQ(transfers[i].out.size(), radio_test::kFmFrames[0].size());
        EXPECT_NE(transfers[i + 1].wanted, 0);
    }
    EXPECT_FALSE(rig.setup.failedProperty().has_value());
}

/// ERR_CMD at the first, a middle and the last property.
// uses-cert: stamp GOLD 35AD-2D71-F063-5456
TEST(PostBootConfigurator, RejectedPropertyStopsAndIsReported)
{
    for (const std::size_t at : {std::size_t{0}, radio_test::kMiddleProperty,
                                 radio_test::kFmFrames.size() - 1}) {
        expectStopOnReply(at, radio_test::kRejectedReply,
                          RadioError::CommandRejected);
    }
}

/// A silent, mute or unreachable chip in mid-sequence stops it too.
// uses-cert: stamp GOLD EDF0-D15A-FDA3-296E
TEST(PostBootConfigurator, TimeoutMuteAndBusStop)
{
    const std::size_t at = radio_test::kMiddleProperty;
    expectStopOnReply(at, radio_test::kBusyReply, RadioError::Timeout);
    expectStopOnReply(at, radio_test::kMuteReply, RadioError::ChipMute);
    ConfiguratorRig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    rig.spi.breakBus(2 * at);
    expectStopAt(rig, at, RadioError::Bus);
}

/// A slow chip passes the boot limit: Timeout and no further frame.
// uses-cert: stamp GOLD 0B79-FE80-4FA1-E610
TEST(PostBootConfigurator, HonoursTheBootLimit)
{
    radio_test::Bench bench;
    radio_test::Wires wires{bench};
    radio_test::FactorySetup setup{wires.transport};
    bench.chip.script().writeMs = radio_test::kSlowTransferMs;
    const radio::BootDeadline deadline(bench.time);
    const auto running = radio::RunningApplication::from(
        radio::SysImage::FmApplication, Band::Fm);
    const auto outcome = setup.apply(*running, deadline);
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(outcome.error(), RadioError::Timeout);
    EXPECT_EQ(bench.journal.size(), radio_test::kSlowCommands);
}
