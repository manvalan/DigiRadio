// uses-cert: stamp-file GOLD 9881-D096-AC21-2AE0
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
// uses-cert: stamp GOLD 1295-BE64-7039-F1D1
struct Rig {
    radio_test::TunerRig chip{radio::BootState::booted(radio::Band::Fm)};
    radio::FmSeekLink link{radio::TunerLink{chip.transport, chip.boot,
                                            chip.stc, radio::Band::Fm}};
};

/// The reading a chip with this reply gives.
// uses-cert: stamp GOLD C492-8E89-2024-EC5B
radio::SeekReading readingOf(std::span<const std::uint8_t> reply)
{
    Rig rig;
    rig.chip.spi.addReply(reply);
    return *rig.link.read();
}

// uses-cert: stamp GOLD 0278-B879-D4E5-4712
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

// uses-cert: stamp GOLD FF05-0244-D5A1-DD63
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

// uses-cert: stamp GOLD CED4-8151-3485-4B2E
TEST(ScanSeekLink, runsWhileStcIsLow)
{
    EXPECT_EQ(readingOf(radio_test::kSeekPendingReply).phase,
              SeekPhase::Running);
}

// uses-cert: stamp GOLD C65A-F22E-9AE0-0D98
TEST(ScanSeekLink, readsAValidStationAndItsFrequency)
{
    const auto reading = readingOf(radio_test::kSeekFoundReply);

    EXPECT_EQ(reading.phase, SeekPhase::Found);
    EXPECT_EQ(reading.signal.frequency.value(), radio_test::kSeekFoundKhz);
    EXPECT_EQ(reading.reach, radio::SeekReach::More);
}

// uses-cert: stamp GOLD 2751-DBD6-3F60-F9AF
TEST(ScanSeekLink, readsTheBandLimit)
{
    const auto reading = readingOf(radio_test::kSeekLimitReply);

    EXPECT_EQ(reading.phase, SeekPhase::BandLimit);
    EXPECT_EQ(reading.reach, radio::SeekReach::BandEnd);
}

// uses-cert: stamp GOLD CCC6-EA0C-DA9E-106A
TEST(ScanSeekLink, cancelsAndWaitsForTheChip)
{
    Rig rig;
    rig.chip.spi.addReply(radio_test::kSeekFoundReply);

    ASSERT_TRUE(rig.link.cancel());

    EXPECT_EQ(rig.chip.writes().front(),
              bytesOf(radio_test::kSeekCancelBytes));
}

// uses-cert: stamp GOLD 0AB2-CA7A-5AE0-B725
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
