// uses-cert: stamp-file GOLD 4D8E-B1D9-7AFD-8046
/// @file
/// The token of a person's command, for the tests of the power chapter.
#pragma once

#include "command_key_for_tests.hpp"
#include "platform/explicit_command.hpp"

namespace power_test {

/// A command as a person would send it over HTTP.
// uses-cert: stamp GOLD 2EAE-10C8-CC45-EAC5
inline platform::ExplicitCommand command()
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Http);
}

}  // namespace power_test
