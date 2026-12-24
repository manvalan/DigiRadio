// uses-cert: stamp-file GOLD 7EA5-6111-DB40-10BE
/// @file
/// The token of a person's command, for the tests of the power chapter.
#pragma once

#include "command_key_for_tests.hpp"
#include "platform/explicit_command.hpp"

namespace power_test {

/// A command as a person would send it over HTTP.
// uses-cert: stamp GOLD B474-F3BE-9075-633D
inline platform::ExplicitCommand command()
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Http);
}

}  // namespace power_test
