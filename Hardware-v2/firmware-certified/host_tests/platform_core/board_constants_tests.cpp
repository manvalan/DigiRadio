// uses-cert: stamp-file GOLD A429-C404-7228-744A
/// @file
/// Host tests of the board pin and probe constants.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "platform/board_constants.hpp"
#include "platform/probe_constants.hpp"

namespace {

/// Every pin of the board, listed by the name the constants give it.
constexpr auto kAllBoardPins = std::array{
    platform::kPinEnableAnalog,  platform::kPinSpiSclk,
    platform::kPinSpiMosi,       platform::kPinSpiMiso,
    platform::kPinSi4684Cs,      platform::kPinSi4684Rstb,
    platform::kPinSi4684Intb,    platform::kPinSi4684Smode,
    platform::kPinAdauCs,        platform::kPinAdauReset,
    platform::kPinAdauSelfBoot,  platform::kPinI2cScl,
    platform::kPinI2cSda,        platform::kPinPowerAlert,
    platform::kPinI2sBclk,       platform::kPinI2sWs,
    platform::kPinI2sDout,       platform::kPinI2sDin,
    platform::kPinBtUartRx,      platform::kPinBtUartTx,
    platform::kPinBtSysCtrl,     platform::kPinBtReset,
    platform::kPinExtFlashCs,    platform::kPinExtFlashSclk,
    platform::kPinExtFlashMosi,  platform::kPinExtFlashMiso,
    platform::kPinBootButton,
};

}  // namespace

// uses-cert: stamp GOLD EFEE-FE8F-9066-8673
TEST(BoardConstants, ProbeListIsStrictlyAscending)
{
    const auto& probes = platform::kProbeAllowedPins;
    for (std::size_t i = 1; i < probes.size(); ++i) {
        EXPECT_LT(probes[i - 1], probes[i]);
    }
}

// uses-cert: stamp GOLD 6488-9FC7-4B8B-5CCA
TEST(BoardConstants, ProbeListSkipsEnableAnalogAndBootButton)
{
    for (const std::uint8_t pin : platform::kProbeAllowedPins) {
        EXPECT_NE(pin, platform::kPinEnableAnalog);
        EXPECT_NE(pin, platform::kPinBootButton);
    }
}

// uses-cert: stamp GOLD 23B2-7DEA-B277-96A2
TEST(BoardConstants, NoTwoBoardPinsShareANumber)
{
    for (std::size_t first = 0; first < kAllBoardPins.size(); ++first) {
        for (std::size_t second = first + 1; second < kAllBoardPins.size();
             ++second) {
            EXPECT_NE(kAllBoardPins[first], kAllBoardPins[second]);
        }
    }
}

// uses-cert: stamp GOLD 2B68-AC96-9755-AD44
TEST(BoardConstants, ProbeWindowIsNotEmpty)
{
    EXPECT_LT(platform::ProbeDurationRange::kMin,
              platform::ProbeDurationRange::kMax);
}

// uses-cert: stamp GOLD 8F27-387F-521F-5C18
TEST(BoardConstants, AnalogDomainListsTheFourBluetoothPins)
{
    const auto& pins = platform::kAnalogDomainPins;
    for (const std::uint8_t pin :
         {platform::kPinBtUartRx, platform::kPinBtUartTx,
          platform::kPinBtSysCtrl, platform::kPinBtReset}) {
        EXPECT_NE(std::ranges::find(pins, pin), pins.end());
    }
}

// uses-cert: stamp GOLD D99B-0D20-28C9-FA53
TEST(BoardConstants, AnalogDomainSkipsEnableAnalogAndBootButton)
{
    for (const std::uint8_t pin : platform::kAnalogDomainPins) {
        EXPECT_NE(pin, platform::kPinEnableAnalog);
        EXPECT_NE(pin, platform::kPinBootButton);
    }
}

// uses-cert: stamp GOLD 8A57-979B-C450-FB91
TEST(BoardConstants, AnalogDomainHasNoDuplicates)
{
    auto pins = platform::kAnalogDomainPins;
    std::ranges::sort(pins);
    EXPECT_EQ(std::ranges::adjacent_find(pins), pins.end());
}
