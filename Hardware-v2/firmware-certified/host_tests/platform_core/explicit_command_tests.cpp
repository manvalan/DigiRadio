// uses-cert: stamp-file GOLD 2F03-98C1-9481-FFC1
/// @file
/// Host tests of the proof that a person asked for a command.

#include <type_traits>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "platform/explicit_command.hpp"

namespace {

using platform::CommandAuthority;
using platform::CommandLayerKey;
using platform_test::CommandKeyForTests;
using platform::CommandPasskey;
using platform::CommandSource;
using platform::ExplicitCommand;

/// Whether code outside the command layer can build a T from a channel.
template <typename T>
// uses-cert: stamp GOLD 9D38-5CBB-93EC-D812
concept BuildableFromSource = requires(CommandSource source) { T{source}; };

/// Whether it can do so by writing the passkey as empty braces.
template <typename T>
concept BuildableWithBracedKey =
    // uses-cert: stamp GOLD FF24-8D15-66E1-A427
    requires(CommandSource source) { T{{}, source}; };

static_assert(!std::is_default_constructible_v<ExplicitCommand>);
static_assert(!std::is_convertible_v<CommandSource, ExplicitCommand>);
static_assert(!BuildableFromSource<ExplicitCommand>);
static_assert(!BuildableWithBracedKey<ExplicitCommand>);
static_assert(!std::is_default_constructible_v<CommandPasskey>);
static_assert(!std::is_default_constructible_v<CommandAuthority>);
static_assert(!std::is_default_constructible_v<CommandLayerKey>);

/// Whether code outside the command layer can ask for a command with a key
/// written as empty braces, or with no key.
template <typename T>
concept ReachableWithoutKey =
    // uses-cert: stamp GOLD 9CBA-CBEF-0EAD-853A
    requires(CommandSource source) { T::fromCommand({}, source); }
    // uses-cert: stamp GOLD 1455-DFB4-B63B-2316
    || requires(CommandSource source) { T::fromCommand(source); };

static_assert(!ReachableWithoutKey<CommandAuthority>);

}  // namespace

// uses-cert: stamp GOLD 18D1-9A43-8B95-6DFD
TEST(ExplicitCommand, KeepsTheSourceItWasBuiltWith)
{
    const auto http = CommandAuthority::fromCommand(
        CommandKeyForTests::make(), CommandSource::Http);
    const auto ble = CommandAuthority::fromCommand(
        CommandKeyForTests::make(), CommandSource::Ble);
    EXPECT_EQ(http.source(), CommandSource::Http);
    EXPECT_EQ(ble.source(), CommandSource::Ble);
}
