// uses-cert: stamp-file GOLD 0208-A4CF-0990-D4C9
/// @file
/// Host tests of the board pin and probe constants.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "platform/analog_pins.hpp"
#include "platform/board_constants.hpp"
#include "platform/probe_constants.hpp"
#include "platform_core/fake_pin_source.hpp"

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

/// Pins that keep their supply at a cut: the flash U3 and the I2C bus.
constexpr auto kPinsThatStayPowered = std::array{
    platform::kPinExtFlashCs,   platform::kPinExtFlashSclk,
    platform::kPinExtFlashMosi, platform::kPinExtFlashMiso,
    platform::kPinI2cScl,       platform::kPinI2cSda,
};

static_assert(std::ranges::find_first_of(platform::kAnalogDomainPins,
                                         kPinsThatStayPowered) ==
                  platform::kAnalogDomainPins.end(),
              "a cut of the analog rails must not float U3 or the I2C bus");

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

// uses-cert: stamp GOLD 3D82-0A73-CF74-3345
TEST(AnalogDomain, TheFilesystemFlashIsNotOnTheCutRails)
{
    for (const core::GpioNumber pin : kPinsThatStayPowered) {
        EXPECT_EQ(std::ranges::count(platform::kAnalogDomainPins, pin), 0);
    }
}

// The release of the cut floats the pins of the list and no other.
// uses-cert: stamp GOLD D0F2-E98B-262A-7A4F
TEST(AnalogDomain, AReleaseTouchesOnlyTheListedPins)
{
    platform_test::FakePinSource source;
    for (const core::GpioNumber pin : kAllBoardPins) {
        source.add(pin);
    }
    ASSERT_TRUE(platform::AnalogPins::fromSource(source).release());

    for (const core::GpioNumber pin : kAllBoardPins) {
        const bool listed =
            std::ranges::count(platform::kAnalogDomainPins, pin) > 0;
        EXPECT_EQ(!source.add(pin).calls().empty(), listed);
    }
}
