// uses-cert: stamp-file GOLD CA57-247B-853B-6E8C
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
// uses-cert: stamp GOLD 9E2B-F29F-434C-0D8A
struct RdsRig {
    ServiceRig radio;

    // uses-cert: stamp GOLD 99EC-87B5-51BC-7639
    RdsRig()
    {
        radio.chip.replies().answerWith(radio_test::kSeenFmRds,
                                        radio_test::rdsReply(
            {{radio_test::kPi, 0, 0, 0}, 0}, 1, radio_test::kFlagSync));
    }

    radio::RdsBox box;
    radio::RdsJob job{box};

    /// One turn of the periodic job; true when it worked.
    // uses-cert: stamp GOLD FA73-43F5-1563-F462
    bool poll()
    {
        return radio.service.poll(job).has_value();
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

/// The job reads the RDS; the tune does not.
// uses-cert: stamp GOLD 45C0-59AF-B37D-334F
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
// uses-cert: stamp GOLD 1BA6-5F82-6922-D1CA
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
// uses-cert: stamp GOLD 0AAD-BB75-1951-C799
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
// uses-cert: stamp GOLD D0EE-88F3-B1BE-D8DA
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
// uses-cert: stamp GOLD 4AB5-5B96-D02C-A43F
TEST(RadioServiceRds, PublishesTheCounters)
{
    RdsRig rig;
    ASSERT_TRUE(rig.run(tuneFm()));
    ASSERT_TRUE(rig.poll());
    EXPECT_EQ(rig.radio.service.publications().reception.read, 1);
}

/// The job publishes the station, and empties the box once DAB runs.
// uses-cert: stamp GOLD 746F-194B-F3AB-2D56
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
