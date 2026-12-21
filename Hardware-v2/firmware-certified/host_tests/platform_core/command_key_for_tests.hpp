// uses-cert: stamp-file GOLD 0A08-CEB0-0202-94A3
/// @file
/// Test-only way to hold the key of the command layer. The product header
/// only declares CommandKeyForTests; it is defined here, in the host tests,
/// so no firmware source can include a definition of it.
#pragma once

#include "platform/explicit_command.hpp"

namespace platform_test {

/// Friend of CommandLayerKey that stands in for the command dispatcher.
// uses-cert: stamp GOLD E8F8-62FD-3A8B-7577
struct CommandKeyForTests {
    /// The key that only the command layer can otherwise make.
    // uses-cert: stamp GOLD 6E72-99DC-32CD-0AE7
    [[nodiscard]] static platform::CommandLayerKey make() noexcept
    {
        return platform::CommandLayerKey{};
    }
};

}  // namespace platform_test
