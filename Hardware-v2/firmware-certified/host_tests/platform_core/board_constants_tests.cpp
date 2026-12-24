// uses-cert: stamp-file GOLD 2DF7-A428-A548-6833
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

// uses-cert: stamp GOLD 4210-9E01-FCEF-701B
TEST(BoardConstants, ProbeListIsStrictlyAscending)
{
    const auto& probes = platform::kProbeAllowedPins;
    for (std::size_t i = 1; i < probes.size(); ++i) {
        EXPECT_LT(probes[i - 1], probes[i]);
    }
}

// uses-cert: stamp GOLD 0E81-C431-97B0-B13F
TEST(BoardConstants, ProbeListSkipsEnableAnalogAndBootButton)
{
    for (const core::GpioNumber pin : platform::kProbeAllowedPins) {
        EXPECT_NE(pin, platform::kPinEnableAnalog);
        EXPECT_NE(pin, platform::kPinBootButton);
    }
}

// uses-cert: stamp GOLD 75BF-4DEA-DCD7-0303
TEST(BoardConstants, NoTwoBoardPinsShareANumber)
{
    for (std::size_t first = 0; first < kAllBoardPins.size(); ++first) {
        for (std::size_t second = first + 1; second < kAllBoardPins.size();
             ++second) {
            EXPECT_NE(kAllBoardPins[first], kAllBoardPins[second]);
        }
    }
}

// uses-cert: stamp GOLD DAD5-224A-EA3A-255A
TEST(BoardConstants, ProbeWindowIsNotEmpty)
{
    EXPECT_LT(platform::ProbeDurationRange::kMin,
              platform::ProbeDurationRange::kMax);
}

// uses-cert: stamp GOLD 78C6-61D6-7A5F-4090
TEST(BoardConstants, AnalogDomainListsTheFourBluetoothPins)
{
    const auto& pins = platform::kAnalogDomainPins;
    for (const core::GpioNumber pin :
         {platform::kPinBtUartRx, platform::kPinBtUartTx,
          platform::kPinBtSysCtrl, platform::kPinBtReset}) {
        EXPECT_NE(std::ranges::find(pins, pin), pins.end());
    }
}

// uses-cert: stamp GOLD AC38-595E-A184-561E
TEST(BoardConstants, AnalogDomainSkipsEnableAnalogAndBootButton)
{
    for (const core::GpioNumber pin : platform::kAnalogDomainPins) {
        EXPECT_NE(pin, platform::kPinEnableAnalog);
        EXPECT_NE(pin, platform::kPinBootButton);
    }
}

// uses-cert: stamp GOLD C32F-852E-88EA-E14B
TEST(BoardConstants, AnalogDomainHasNoDuplicates)
{
    auto pins = platform::kAnalogDomainPins;
    std::ranges::sort(pins);
    EXPECT_EQ(std::ranges::adjacent_find(pins), pins.end());
}
