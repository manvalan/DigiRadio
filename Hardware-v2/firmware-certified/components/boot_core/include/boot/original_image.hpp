// uses-cert: stamp-file GOLD 40B0-3BA8-1DC8-7E40
/// @file
/// Ports to the original image of the flash and to the digest of a slot.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"
#include "boot/slot_state.hpp"
#include "core/id_ranges.hpp"

namespace boot {

/// What is known about the original image. A read never touches the flash
/// and never blocks for long, so any task may make it.
// uses-cert: stamp GOLD 7285-FCCA-CE4C-C64C
class IOriginalImage {
public:
    /// Lets the concrete port release its resources.
    virtual ~IOriginalImage() = default;

    /// What has been found so far.
    [[nodiscard]] virtual OriginalImage known() const = 0;
};

/// The digest of the image in a slot. A read may hash the whole image, so no
/// time-critical task and no request handler makes it.
// uses-cert: stamp GOLD 4ECE-0311-E203-5BD9
class ISlotDigest {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISlotDigest() = default;

    /// The SHA-256 appended to the image of the slot; SlotReadFailed when it
    /// cannot be read.
    [[nodiscard]] virtual std::expected<core::Sha256Digest, BootError>
    digestOf(core::SlotIndex slot) const = 0;
};

}  // namespace boot
