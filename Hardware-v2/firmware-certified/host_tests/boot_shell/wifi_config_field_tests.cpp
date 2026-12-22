// uses-cert: stamp-file GOLD F819-F3DD-C2C7-660B
/// @file
/// Host tests of the copy of SSID and passphrase into the driver fields.

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string>

#include <gtest/gtest.h>

#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/wifi_config_field.hpp"
#include "shell_test_constants.hpp"

namespace {

using SsidField =
    std::array<std::uint8_t, boot_shell_test::kSsidFieldBytes>;
using PassField =
    std::array<std::uint8_t, boot_shell_test::kPassphraseFieldBytes>;

/// A field in which no byte has been written by a copy.
template <class Field>
// uses-cert: stamp GOLD 8FD9-525E-7F6E-1334
Field unwritten()
{
    Field field{};
    field.fill(boot_shell_test::kUnwrittenByte);
    return field;
}

/// The text of the first bytes of a field.
// uses-cert: stamp GOLD DAB0-966D-A08B-5AB9
std::string textOf(std::span<const std::uint8_t> bytes)
{
    return std::string(bytes.begin(), bytes.end());
}

/// True when every byte is zero.
// uses-cert: stamp GOLD BC83-90FB-D558-6209
bool allZero(std::span<const std::uint8_t> bytes)
{
    return std::ranges::all_of(bytes, [](std::uint8_t b) { return b == 0; });
}

}  // namespace

/// An SSID as long as the field arrives whole, with no terminator.
// uses-cert: stamp GOLD C183-37DC-2F3D-B544
TEST(WifiConfigField, AnSsidOfMaximumBytesArrivesWhole)
{
    const std::string ssid =
        std::string(boot::kWifiSsidMaxBytes - 1, 'a') + 'z';
    ASSERT_TRUE(boot::WifiCredentials::create(ssid, "").has_value());
    auto field = unwritten<SsidField>();
    boot_shell::fillWholeField(field, ssid);
    EXPECT_EQ(textOf(field), ssid);
}

/// An SSID of one byte is followed by zeros only.
// uses-cert: stamp GOLD BF2B-E06D-C442-9495
TEST(WifiConfigField, AnSsidOfOneByteIsFollowedByZeros)
{
    auto field = unwritten<SsidField>();
    boot_shell::fillWholeField(field, "x");
    EXPECT_EQ(field.front(), 'x');
    EXPECT_TRUE(allZero(std::span(field).subspan(1)));
}

/// An SSID longer than the field is refused before any copy.
// uses-cert: stamp GOLD C653-DBC2-1B8F-80BA
TEST(WifiConfigField, AnSsidLongerThanTheMaximumIsRefused)
{
    const std::string ssid(boot::kWifiSsidMaxBytes + 1, 'a');
    const auto made = boot::WifiCredentials::create(ssid, "");
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::CredError::SsidTooLong);
}

/// The copy never writes past the field it was given.
// uses-cert: stamp GOLD BCA9-F517-D67A-3A43
TEST(WifiConfigField, ALongerTextStopsAtTheEndOfTheField)
{
    auto field = unwritten<PassField>();
    const std::span<std::uint8_t> half =
        std::span(field).first(boot_shell_test::kSsidFieldBytes);
    boot_shell::fillWholeField(
        half, std::string(boot_shell_test::kPassphraseFieldBytes, 'a'));
    EXPECT_EQ(textOf(half), std::string(half.size(), 'a'));
    EXPECT_EQ(field[half.size()], boot_shell_test::kUnwrittenByte);
}

/// The longest passphrase arrives whole and ends with its terminator.
// uses-cert: stamp GOLD 2635-65B4-7A64-7B38
TEST(WifiConfigField, ThePassphraseKeepsItsTerminator)
{
    const std::string pass(boot::kWifiPassphraseMaxBytes, 'p');
    auto field = unwritten<PassField>();
    boot_shell::fillTerminatedField(field, pass);
    EXPECT_EQ(textOf(std::span(field).first(pass.size())), pass);
    EXPECT_EQ(field.back(), 0);
}

/// A text as long as a terminated field loses its last byte, not the end.
// uses-cert: stamp GOLD 0AFB-5990-2B32-5435
TEST(WifiConfigField, ATerminatedFieldNeverLosesItsTerminator)
{
    auto field = unwritten<PassField>();
    boot_shell::fillTerminatedField(field, std::string(field.size(), 'p'));
    EXPECT_EQ(textOf(std::span(field).first(field.size() - 1)),
              std::string(field.size() - 1, 'p'));
    EXPECT_EQ(field.back(), 0);
}
