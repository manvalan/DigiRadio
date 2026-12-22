// uses-cert: stamp-file GOLD E385-EA8A-0ED8-1E95
/// @file
/// Port to the digest of the image that runs.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"
#include "core/ids.hpp"

namespace boot {

/// The running image, as its bytes in flash identify it. A read changes
/// nothing; it may hash the whole image, so it belongs to the confirm task.
// uses-cert: stamp GOLD 76E7-EA53-FC99-AB10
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
