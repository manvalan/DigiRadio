// uses-cert: stamp-file GOLD 45C8-7270-984B-7EFA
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
// uses-cert: stamp GOLD B518-4545-4C75-646E
concept BuildableFromSource = requires(CommandSource source) { T{source}; };

/// Whether it can do so by writing the passkey as empty braces.
template <typename T>
concept BuildableWithBracedKey =
    // uses-cert: stamp GOLD CCCA-16A2-0C37-8698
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
    // uses-cert: stamp GOLD 480F-0968-625F-C943
    requires(CommandSource source) { T::fromCommand({}, source); }
    // uses-cert: stamp GOLD 1BC5-2C07-BEC1-0D42
    || requires(CommandSource source) { T::fromCommand(source); };

static_assert(!ReachableWithoutKey<CommandAuthority>);

}  // namespace

// uses-cert: stamp GOLD 0B76-E6FB-3E55-FF7B
TEST(ExplicitCommand, KeepsTheSourceItWasBuiltWith)
{
    const auto http = CommandAuthority::fromCommand(
        CommandKeyForTests::make(), CommandSource::Http);
    const auto ble = CommandAuthority::fromCommand(
        CommandKeyForTests::make(), CommandSource::Ble);
    EXPECT_EQ(http.source(), CommandSource::Http);
    EXPECT_EQ(ble.source(), CommandSource::Ble);
}
