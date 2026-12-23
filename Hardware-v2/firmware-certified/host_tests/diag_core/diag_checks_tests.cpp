// uses-cert: stamp-file GOLD 10D4-F95D-357B-92A2
/// @file
/// Host tests of the expected list of checks and of a reading.

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "diag/diag_check.hpp"
#include "diag/diag_checks.hpp"

namespace {

using diag::PeripheralCheck;

/// The list as written by hand from the approved sheet.
constexpr std::array kSheetChecks = {
    PeripheralCheck::Charger, PeripheralCheck::Gauge,
    PeripheralCheck::FlashU3, PeripheralCheck::FlashU7,
    PeripheralCheck::Eui64,   PeripheralCheck::Dsp,
    PeripheralCheck::Radio,   PeripheralCheck::Bt,
    PeripheralCheck::Si4684Store, PeripheralCheck::AnalogGate,
    PeripheralCheck::Battery, PeripheralCheck::Filesystem};

/// Names as written by hand, in the same order.
constexpr auto kSheetNames = std::to_array<std::string_view>({
    "charger", "gauge", "flash_u3", "flash_u7",    "eui64",
    "dsp",     "radio", "bt",       "si4684_store", "analog_gate",
    "battery", "filesystem"});

/// True when the value is one of the enumerators. GCC writes a value that
/// has no enumerator as a cast, "(diag::PeripheralCheck)11".
template <PeripheralCheck Check>
// uses-cert: stamp GOLD 947F-A168-BE73-844C
consteval bool isEnumerator()
{
    const std::string_view name = __PRETTY_FUNCTION__;
    return name.find("(diag::PeripheralCheck)") == std::string_view::npos;
}

// A check added to the enum, or left out of a list, does not build.
static_assert(diag::kExpectedChecks == kSheetChecks);
static_assert(isEnumerator<kSheetChecks.back()>());
static_assert(!isEnumerator<static_cast<PeripheralCheck>(
                  kSheetChecks.size())>());

}  // namespace

// uses-cert: stamp GOLD 0856-D727-C8AC-FBC0
TEST(DiagChecks, ExpectedListIsTheOneOfTheSheet)
{
    EXPECT_EQ(diag::kExpectedChecks, kSheetChecks);
}

// uses-cert: stamp GOLD D727-A954-6781-53FF
TEST(DiagChecks, EveryCheckHasItsFixedName)
{
    ASSERT_EQ(diag::kPeripheralCheckNames.size(), kSheetNames.size());
    for (std::size_t at = 0; at < kSheetNames.size(); ++at) {
        EXPECT_EQ(diag::kPeripheralCheckNames[at], kSheetNames[at]);
    }
}

// uses-cert: stamp GOLD B6DF-0A8A-9ED8-25A0
TEST(DiagReading, DefaultIsNotRunWithoutDetail)
{
    const diag::Reading reading;
    EXPECT_EQ(reading.outcome, diag::Outcome::NotRun);
    EXPECT_STREQ(reading.detail.data(), "");
}

// uses-cert: stamp GOLD D425-B193-07F8-2125
TEST(DiagReading, DetailThatFitsIsKeptWhole)
{
    const std::string text(diag::kDetailSize - 1, 'a');
    const auto reading = diag::makeReading(diag::Outcome::Passed, text);
    EXPECT_EQ(reading.outcome, diag::Outcome::Passed);
    EXPECT_EQ(std::string{reading.detail.data()}, text);
}

// uses-cert: stamp GOLD 3337-CE8A-5945-8B30
TEST(DiagReading, LongDetailIsCutAndStaysTerminated)
{
    const std::string text(diag::kDetailSize + 1, 'b');
    const auto reading = diag::makeReading(diag::Outcome::Failed, text);
    EXPECT_EQ(reading.detail.back(), '\0');
    EXPECT_EQ(std::string{reading.detail.data()},
              text.substr(0, diag::kDetailSize - 1));
}
