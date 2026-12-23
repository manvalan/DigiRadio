// uses-cert: stamp-file GOLD B233-4D8A-1CE9-AC56
/// @file
/// ESP-IDF reads of the digest appended to the running image and to the image
/// of a slot.
#pragma once

#include "boot/original_image.hpp"
#include "boot/running_image.hpp"

namespace boot_shell {

/// Reads the running partition. Compiled for the target only.
// uses-cert: stamp GOLD 8BA5-CD10-EB9C-2968
class IdfImageDigest final : public boot::IRunningImage {
public:
    /// The appended SHA-256, which ESP-IDF recomputes over the image in
    /// flash before it answers; SlotReadFailed when that fails.
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError>
    appendedDigest() const override;
};

/// Reads the OTA partition of a slot. Compiled for the target only.
// uses-cert: stamp GOLD 5F42-13D7-8C40-3C47
class IdfSlotDigest final : public boot::ISlotDigest {
public:
    /// The appended SHA-256, which ESP-IDF verifies against the image in
    /// flash before it answers; SlotReadFailed when that fails.
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError> digestOf(
        core::SlotIndex slot) const override;
};

}  // namespace boot_shell
