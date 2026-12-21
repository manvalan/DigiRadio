// uses-cert: stamp-file GOLD 3931-8EC8-E1EE-7187
/// @file
/// Host tests of the proof that a person asked for a command.

#include <type_traits>

#include <gtest/gtest.h>

#include "platform/explicit_command.hpp"

namespace {

using platform::CommandAuthority;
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

}  // namespace

// uses-cert: stamp GOLD DC40-A6A5-1FAE-F147
TEST(ExplicitCommand, KeepsTheSourceItWasBuiltWith)
{
    const auto http = CommandAuthority::fromCommand(CommandSource::Http);
    const auto ble = CommandAuthority::fromCommand(CommandSource::Ble);
    EXPECT_EQ(http.source(), CommandSource::Http);
    EXPECT_EQ(ble.source(), CommandSource::Ble);
}
