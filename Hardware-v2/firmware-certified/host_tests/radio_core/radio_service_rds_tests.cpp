// uses-cert: stamp-file GOLD 882C-60AE-3C7E-AE8B
/// @file
/// Host tests of the RDS in the radio service.

#include <gtest/gtest.h>

#include <algorithm>

#include "radio/radio_service.hpp"
#include "radio/rds_job.hpp"
#include "rds_frames.hpp"
#include "fm_test_values.hpp"
#include "service_rig.hpp"
#include "service_test_constants.hpp"

namespace {

using radio_test::ServiceRig;

/// The FM command of the tests.
// uses-cert: stamp GOLD 1140-D4D7-C8A4-4393
radio::RadioCommand tuneFm()
{
    return radio::command::TuneFm{
        *radio_test::fmAt(radio_test::kMidKhz)};
}

/// The DAB command of the tests.
// uses-cert: stamp GOLD 677F-9B24-D777-3A77
radio::RadioCommand tuneDab()
{
    return radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex)};
}

/// A rig whose chip has one group with this PI in its FIFO.
// uses-cert: stamp GOLD 0A74-000A-9581-C963
struct RdsRig {
    ServiceRig radio;

    // uses-cert: stamp GOLD FE48-E63A-6199-4569
    RdsRig()
    {
        radio.chip.replies().answerWith(radio_test::kSeenFmRds,
                                        radio_test::rdsReply(
            {{radio_test::kPi, 0, 0, 0}, 0}, 1, radio_test::kFlagSync));
    }

    radio::RdsBox box;
    radio::RdsJob job{box};

    /// One turn of the periodic job; true when it worked.
    // uses-cert: stamp GOLD 3F55-A705-687A-AFAB
    bool poll()
    {
        return radio.service.poll(job).has_value();
    }

    /// Runs a command; true when it worked.
    // uses-cert: stamp GOLD D56B-626C-A1C1-1F8E
    bool run(const radio::RadioCommand& command)
    {
        return radio.service.handle(command).outcome.has_value();
    }

    /// Times FM_RDS_STATUS went to the chip.
    // uses-cert: stamp GOLD 6B72-C5FA-E57A-8CF9
    [[nodiscard]] std::size_t rdsReads() const
    {
        const auto sent = radio.opcodes();
        return static_cast<std::size_t>(std::ranges::count(
            sent, std::uint32_t{radio_test::kSeenFmRds}));
    }

    /// The published PI, or zero.
    // uses-cert: stamp GOLD BEEF-4E0C-0BA7-EAD2
    [[nodiscard]] std::uint16_t pi() const
    {
        const auto id = radio.service.publications().programme.station;
        return id.programId ? id.programId->value() : 0;
    }
};

}  // namespace

/// The job reads the RDS; the tune does not.
// uses-cert: stamp GOLD 4F9A-29CD-7B2D-4A9E
TEST(RadioServiceRds, TheJobReadsTheStation)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    EXPECT_EQ(rig.rdsReads(), 0);
    ASSERT_TRUE(rig.poll());
    ASSERT_TRUE(rig.poll());
    EXPECT_EQ(rig.rdsReads(), 2);
    EXPECT_EQ(rig.pi(), radio_test::kPi);
}

/// Right after a tune nothing of the station before is published.
// uses-cert: stamp GOLD D6B3-FB87-59C2-94C5
TEST(RadioServiceRds, TuneForgetsTheStation)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    ASSERT_TRUE(rig.poll());
    ASSERT_TRUE(rig.poll());
    ASSERT_TRUE(rig.run(tuneFm()));
    EXPECT_EQ(rig.pi(), 0);
}

/// In DAB nothing of the RDS is read or published.
// uses-cert: stamp GOLD BF19-DA5A-6781-2B1E
TEST(RadioServiceRds, DabReadsNoRds)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    ASSERT_TRUE(rig.poll());
    ASSERT_TRUE(rig.poll());
    ASSERT_TRUE(rig.run(tuneDab()));
    ASSERT_TRUE(rig.poll());
    EXPECT_EQ(rig.rdsReads(), 2);
    EXPECT_EQ(rig.pi(), 0);
}

/// With the analog side off no byte goes on the bus.
// uses-cert: stamp GOLD 4FD1-36B8-0C2A-7450
TEST(RadioServiceRds, AnalogOffUsesNoBus)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    ASSERT_TRUE(rig.poll());
    ASSERT_TRUE(rig.poll());
    rig.radio.seams.analog.on = false;
    const std::size_t before = rig.radio.chip.transfers();
    EXPECT_FALSE(rig.poll());
    EXPECT_EQ(rig.radio.chip.transfers(), before);
    EXPECT_EQ(rig.pi(), 0);
}

/// The counters of the reception are published with the station.
// uses-cert: stamp GOLD 70CF-68C6-89F1-671C
TEST(RadioServiceRds, PublishesTheCounters)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    ASSERT_TRUE(rig.poll());
    EXPECT_EQ(rig.radio.service.publications().reception.read, 1);
}

/// The job publishes the station, and empties the box once DAB runs.
// uses-cert: stamp GOLD A8D3-3FD0-A6C3-8172
TEST(RadioServiceRds, TheJobPublishesAndWithdraws)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    ASSERT_TRUE(rig.poll());
    ASSERT_TRUE(rig.poll());
    EXPECT_TRUE(rig.box.snapshot().station.programId.has_value());
    ASSERT_TRUE(rig.run(tuneDab()));
    ASSERT_TRUE(rig.poll());
    EXPECT_FALSE(rig.box.snapshot().station.programId.has_value());
}
