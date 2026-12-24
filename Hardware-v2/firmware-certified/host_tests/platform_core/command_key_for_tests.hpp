// uses-cert: stamp-file GOLD D152-C389-D3CA-4B6A
/// @file
/// Test-only way to hold the key of the command layer. The product header
/// only declares CommandKeyForTests; it is defined here, in the host tests,
/// so no firmware source can include a definition of it.
#pragma once

#include "platform/explicit_command.hpp"

namespace platform_test {

/// Friend of CommandLayerKey that stands in for the command dispatcher.
// uses-cert: stamp GOLD AC2E-65FB-B387-A460
struct CommandKeyForTests {
    /// The key that only the command layer can otherwise make.
    // uses-cert: stamp GOLD 3286-D3AF-6279-F4E2
    [[nodiscard]] static platform::CommandLayerKey make() noexcept
    {
        return platform::CommandLayerKey{};
    }
};

}  // namespace platform_test
