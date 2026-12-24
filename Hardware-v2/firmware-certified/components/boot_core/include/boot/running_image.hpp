// uses-cert: stamp-file GOLD 25D9-C51C-655C-6D75
/// @file
/// Port to the digest of the image that runs.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"
#include "core/ids.hpp"

namespace boot {

/// The running image, as its bytes in flash identify it. A read changes
/// nothing; it may hash the whole image, so no time-critical task makes it.
// uses-cert: stamp GOLD 3725-74D7-C4BD-498F
class IRunningImage {
public:
    /// Lets the concrete port release its resources.
    virtual ~IRunningImage() = default;

    /// The SHA-256 appended to the binary, over every byte before it. Not
    /// the ELF digest of the app descriptor, which is a field that any
    /// other image may carry.
    [[nodiscard]] virtual std::expected<core::Sha256Digest, BootError>
    appendedDigest() const = 0;
};

}  // namespace boot
