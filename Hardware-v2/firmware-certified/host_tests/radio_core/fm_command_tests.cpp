// uses-cert: stamp-file GOLD 226C-7C4E-8733-00B4
/// @file
/// Host tests of the bytes of the FM commands.

#include <algorithm>
#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "fm_test_constants.hpp"
#include "radio/fm_command.hpp"

namespace {

/// True when tuning to khz gives exactly the expected bytes.
// uses-cert: stamp GOLD DF65-1DEC-2ED3-57E5
bool tunes(
    std::uint32_t khz,
    const std::array<std::uint8_t, radio_test::kTuneLength>& expected)
{
    const auto frequency = radio::FmFrequency::fromKHz(khz);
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
