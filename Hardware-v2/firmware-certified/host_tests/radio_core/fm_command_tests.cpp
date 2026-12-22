// uses-cert: stamp-file GOLD 1904-22E8-7AA5-42BF
/// @file
/// Host tests of the bytes of the FM commands.

#include <algorithm>
#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "fm_test_values.hpp"
#include "fm_test_constants.hpp"
#include "radio/fm_command.hpp"

namespace {

/// True when tuning to khz gives exactly the expected bytes.
// uses-cert: stamp GOLD 2448-A629-472B-0E72
bool tunes(
    std::uint32_t khz,
    const std::array<std::uint8_t, radio_test::kTuneLength>& expected)
{
    const auto frequency = radio_test::fmAt(khz);
    return frequency.has_value() &&
           std::ranges::equal(radio::fmTuneFreq(*frequency).bytes(),
                              expected);
}

}  // namespace

/// FM_TUNE_FREQ carries the frequency low byte first, antcap automatic.
// uses-cert: stamp GOLD 7230-0260-9C18-9D60
TEST(FmCommand, TuneHasTheLegacyBytes)
{
    EXPECT_TRUE(tunes(radio_test::kLowKhz, radio_test::kTuneLowBytes));
    EXPECT_TRUE(tunes(radio_test::kMidKhz, radio_test::kTuneMidBytes));
    EXPECT_TRUE(tunes(radio_test::kHighKhz, radio_test::kTuneHighBytes));
}

/// FM_RSQ_STATUS has one argument, whose bit 0 clears the STC interrupt.
// uses-cert: stamp GOLD 0168-3C5E-B475-BA21
TEST(FmCommand, RsqStatusSendsStcAckOnlyWhenAsked)
{
    EXPECT_TRUE(std::ranges::equal(
        radio::fmRsqStatus(radio::StcAck::Keep).bytes(),
        radio_test::kRsqKeepBytes));
    EXPECT_TRUE(std::ranges::equal(
        radio::fmRsqStatus(radio::StcAck::Clear).bytes(),
        radio_test::kRsqClearBytes));
}

/// A forced capacitor travels in the ANTCAP bytes.
// uses-cert: stamp GOLD 64CA-2BEF-81A7-1EF9
TEST(FmCommand, TuneCarriesTheAntennaCapacitor)
{
    const auto capacitor =
        radio::AntennaCapacitor::make(radio_test::kForcedAntCap);
    const auto frequency = radio_test::fmAt(radio_test::kMidKhz);
    ASSERT_TRUE(capacitor.has_value() && frequency.has_value());
    EXPECT_TRUE(std::ranges::equal(
        radio::fmTuneFreq(*frequency, *capacitor).bytes(),
        radio_test::kTuneMidForcedBytes));
}

/// Past 128 the chip has no capacitor.
// uses-cert: stamp GOLD 2001-987E-1FA3-7DFC
TEST(AntennaCapacitor, RefusesPastTheRangeOfTheChip)
{
    const auto past =
        radio::AntennaCapacitor::make(radio_test::kAntCapPastMax);
    ASSERT_FALSE(past.has_value());
    EXPECT_EQ(past.error(), radio::RadioError::BadArgument);
    EXPECT_EQ(radio::AntennaCapacitor::automatic().chipValue(), 0);
}
