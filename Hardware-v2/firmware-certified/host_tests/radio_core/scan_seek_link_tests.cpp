// uses-cert: stamp-file GOLD 4724-4F4B-C058-8081
/// @file
/// Host tests of the FM seek commands.

#include <gtest/gtest.h>

#include "radio/fm_command.hpp"
#include "radio/fm_seek_link.hpp"
#include "scan_test_constants.hpp"
#include "tuner_rig.hpp"

namespace {

using radio::SeekPhase;
using radio_test::bytesOf;

/// A seek link over a chip that runs FM.
// uses-cert: stamp GOLD 40A7-D904-7717-F2FB
struct Rig {
    radio_test::TunerRig chip{radio::BootState::booted(radio::Band::Fm)};
    radio::FmSeekLink link{radio::TunerLink{chip.transport, chip.boot,
                                            chip.stc, radio::Band::Fm}};
};

/// The reading a chip with this reply gives.
// uses-cert: stamp GOLD A295-4009-E5CD-7A6F
radio::SeekReading readingOf(std::span<const std::uint8_t> reply)
{
    Rig rig;
    rig.chip.spi.addReply(reply);
    return *rig.link.read();
}

// uses-cert: stamp GOLD 11EB-9A05-521A-F171
TEST(ScanSeekCommands, matchTheLegacyBytes)
{
    const auto up =
        radio::fmSeekStart(radio::SeekWay::Up, radio::SeekWrap::Wrap);
    const auto down =
        radio::fmSeekStart(radio::SeekWay::Down, radio::SeekWrap::Halt);

    EXPECT_EQ(bytesOf(up.bytes()), bytesOf(radio_test::kSeekUpWrapBytes));
    EXPECT_EQ(bytesOf(down.bytes()),
              bytesOf(radio_test::kSeekDownHaltBytes));
    EXPECT_EQ(bytesOf(radio::fmRsqCancel().bytes()),
              bytesOf(radio_test::kSeekCancelBytes));
}

// uses-cert: stamp GOLD 95AE-81B6-695C-82CA
TEST(ScanSeekLink, clearsStcBeforeItStarts)
{
    Rig rig;
    rig.chip.spi.addReply(radio_test::kSeekPendingReply);

    ASSERT_TRUE(rig.link.begin(radio::SeekWay::Up, radio::SeekWrap::Wrap));

    const auto writes = rig.chip.writes();
    ASSERT_EQ(writes.size(), 2U);
    EXPECT_EQ(writes[0], bytesOf(radio_test::kSeekClearBytes));
    EXPECT_EQ(writes[1], bytesOf(radio_test::kSeekUpWrapBytes));
}

// uses-cert: stamp GOLD 2FB4-551C-0C2B-9778
TEST(ScanSeekLink, runsWhileStcIsLow)
{
    EXPECT_EQ(readingOf(radio_test::kSeekPendingReply).phase,
              SeekPhase::Running);
}

// uses-cert: stamp GOLD C7F0-BF49-98E0-2CBE
TEST(ScanSeekLink, readsAValidStationAndItsFrequency)
{
    const auto reading = readingOf(radio_test::kSeekFoundReply);

    EXPECT_EQ(reading.phase, SeekPhase::Found);
    EXPECT_EQ(reading.signal.frequency.value(), radio_test::kSeekFoundKhz);
    EXPECT_EQ(reading.reach, radio::SeekReach::More);
}

// uses-cert: stamp GOLD 319F-15FA-9E95-362C
TEST(ScanSeekLink, readsTheBandLimit)
{
    const auto reading = readingOf(radio_test::kSeekLimitReply);

    EXPECT_EQ(reading.phase, SeekPhase::BandLimit);
    EXPECT_EQ(reading.reach, radio::SeekReach::BandEnd);
}

// uses-cert: stamp GOLD 9DBA-0C48-26CB-A1E6
TEST(ScanSeekLink, cancelsAndWaitsForTheChip)
{
    Rig rig;
    rig.chip.spi.addReply(radio_test::kSeekFoundReply);

    ASSERT_TRUE(rig.link.cancel());

    EXPECT_EQ(rig.chip.writes().front(),
              bytesOf(radio_test::kSeekCancelBytes));
}

// uses-cert: stamp GOLD 7AD8-89D4-D393-9814
TEST(ScanSeekLink, usesNoBusWithoutFm)
{
    radio_test::TunerRig chip{radio::BootState::booted(radio::Band::Dab)};
    radio::FmSeekLink link{radio::TunerLink{chip.transport, chip.boot,
                                            chip.stc, radio::Band::Fm}};

    EXPECT_EQ(link.begin(radio::SeekWay::Up, radio::SeekWrap::Halt).error(),
              radio::RadioError::WrongBand);
    EXPECT_TRUE(chip.spi.transfers().empty());
}

}  // namespace
