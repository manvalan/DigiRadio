// uses-cert: stamp-file GOLD 8DB2-292C-8F7C-7455
/// @file
/// ESP-IDF read of the digest appended to the running image.
#pragma once

#include "boot/running_image.hpp"

namespace boot_shell {

/// Reads the running partition. Compiled for the target only.
// uses-cert: stamp GOLD 3C64-F514-FBFC-81E8
class IdfImageDigest final : public boot::IRunningImage {
public:
    /// The appended SHA-256, which ESP-IDF recomputes over the image in
    /// flash before it answers; SlotReadFailed when that fails.
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError>
    appendedDigest() const override;
};

}  // namespace boot_shell
