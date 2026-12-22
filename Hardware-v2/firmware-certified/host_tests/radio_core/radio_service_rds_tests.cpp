// uses-cert: stamp-file GOLD AA70-726C-17EA-BD60
/// @file
/// Host tests of the RDS in the radio service.

#include <gtest/gtest.h>

#include <algorithm>

#include "radio/radio_service.hpp"
#include "rds_frames.hpp"
#include "fm_test_values.hpp"
#include "service_rig.hpp"
#include "service_test_constants.hpp"

namespace {

using radio_test::ServiceRig;

/// The FM command of the tests.
// uses-cert: stamp GOLD AF05-5A20-9F4F-B572
radio::RadioCommand tuneFm()
{
    return radio::command::TuneFm{
        *radio_test::fmAt(radio_test::kMidKhz)};
}

/// The DAB command of the tests.
// uses-cert: stamp GOLD 5B08-4C86-F483-250A
radio::RadioCommand tuneDab()
{
    return radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex)};
}

/// A rig whose chip has one group with this PI in its FIFO.
// uses-cert: stamp GOLD 7F7E-C3B6-8A55-A357
struct RdsRig {
    ServiceRig radio;

    // uses-cert: stamp GOLD 2AC2-29E4-0BA8-F0E3
    RdsRig()
    {
        radio.chip.replies().hearRds(radio_test::rdsReply(
            {{radio_test::kPi, 0, 0, 0}, 0}, 1, radio_test::kFlagSync));
    }

    /// Runs a command; true when it worked.
    // uses-cert: stamp GOLD 5DDF-A36C-E008-50FB
    bool run(const radio::RadioCommand& command)
    {
        return radio.service.handle(command).outcome.has_value();
    }

    /// Times FM_RDS_STATUS went to the chip.
    // uses-cert: stamp GOLD E253-3787-188D-BCBD
    [[nodiscard]] std::size_t rdsReads() const
    {
        const auto sent = radio.opcodes();
        return static_cast<std::size_t>(std::ranges::count(
            sent, std::uint32_t{radio_test::kSeenFmRds}));
    }

    /// The published PI, or zero.
    // uses-cert: stamp GOLD 0F08-4577-A7D0-DD4D
    [[nodiscard]] std::uint16_t pi() const
    {
        const auto id = radio.service.publications().programme.station;
        return id.programId ? id.programId->value() : 0;
    }
};

}  // namespace

/// The refresh reads the RDS; the tune does not.
// uses-cert: stamp GOLD 136F-1DE3-A42A-A383
TEST(RadioServiceRds, RefreshReadsTheStation)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    EXPECT_EQ(rig.rdsReads(), 0);
    ASSERT_TRUE(rig.run(radio::command::Refresh{}));
    ASSERT_TRUE(rig.run(radio::command::Refresh{}));
    EXPECT_EQ(rig.rdsReads(), 2);
    EXPECT_EQ(rig.pi(), radio_test::kPi);
}

/// Right after a tune nothing of the station before is published.
// uses-cert: stamp GOLD A706-69F2-ACC9-5C13
TEST(RadioServiceRds, TuneForgetsTheStation)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    ASSERT_TRUE(rig.run(radio::command::Refresh{}));
    ASSERT_TRUE(rig.run(radio::command::Refresh{}));
    ASSERT_TRUE(rig.run(tuneFm()));
    EXPECT_EQ(rig.pi(), 0);
}

/// In DAB nothing of the RDS is read or published.
// uses-cert: stamp GOLD B7B0-5521-A5B6-1A11
TEST(RadioServiceRds, DabReadsNoRds)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    ASSERT_TRUE(rig.run(radio::command::Refresh{}));
    ASSERT_TRUE(rig.run(radio::command::Refresh{}));
    ASSERT_TRUE(rig.run(tuneDab()));
    ASSERT_TRUE(rig.run(radio::command::Refresh{}));
    EXPECT_EQ(rig.rdsReads(), 2);
    EXPECT_EQ(rig.pi(), 0);
}

/// With the analog side off no byte goes on the bus.
// uses-cert: stamp GOLD 4405-4F28-C395-93AA
TEST(RadioServiceRds, AnalogOffUsesNoBus)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    ASSERT_TRUE(rig.run(radio::command::Refresh{}));
    ASSERT_TRUE(rig.run(radio::command::Refresh{}));
    rig.radio.seams.analog.on = false;
    const std::size_t before = rig.radio.chip.transfers();
    EXPECT_FALSE(rig.run(radio::command::Refresh{}));
    EXPECT_EQ(rig.radio.chip.transfers(), before);
    EXPECT_EQ(rig.pi(), 0);
}

/// The counters of the reception are published with the station.
// uses-cert: stamp GOLD 26F0-874F-26DF-8648
TEST(RadioServiceRds, PublishesTheCounters)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    ASSERT_TRUE(rig.run(radio::command::Refresh{}));
    EXPECT_EQ(rig.radio.service.publications().reception.read, 1);
}
