// uses-cert: stamp-file GOLD B1CC-6AAD-068A-4259
/// @file
/// Port of the one writer of the safe Wi-Fi namespace.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/safe_copy_credentials.hpp"

namespace boot {

/// Why the copy could not be stored.
enum class MirrorError : std::uint8_t {
    OpenFailed,
    WriteFailed,
    CommitFailed
};

/// Writes the network the safe image joins. It takes only credentials the
/// safe image can read whole, and offers no erase.
// uses-cert: stamp GOLD 3D67-AF4B-3F29-BDAA
class ISafeNetworkMirror {
public:
    /// Lets the concrete writer release its resources.
    virtual ~ISafeNetworkMirror() = default;

    /// Replaces the name and the password of the safe image.
    [[nodiscard]] virtual std::expected<void, MirrorError> store(
        const SafeCopyCredentials& credentials) = 0;
};

}  // namespace boot
