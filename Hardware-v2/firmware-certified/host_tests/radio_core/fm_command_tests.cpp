// uses-cert: stamp-file GOLD 83BC-C7C2-85BD-42C2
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
// uses-cert: stamp GOLD F182-7D36-2418-575F
TEST(FmCommand, TuneHasTheLegacyBytes)
{
    EXPECT_TRUE(tunes(radio_test::kLowKhz, radio_test::kTuneLowBytes));
    EXPECT_TRUE(tunes(radio_test::kMidKhz, radio_test::kTuneMidBytes));
    EXPECT_TRUE(tunes(radio_test::kHighKhz, radio_test::kTuneHighBytes));
}
