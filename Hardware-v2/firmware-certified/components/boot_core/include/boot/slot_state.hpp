// uses-cert: stamp-file GOLD C94C-1924-4623-A929
/// @file
/// What is read about an OTA slot besides its content: the state the OTA data
/// records for it and whether it holds the original image.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "boot/partition_constants.hpp"
#include "core/ids.hpp"

namespace boot {

/// The state the OTA data records for the image of a slot.
enum class SlotState : std::uint8_t {
    New,
    Pending,
    Valid,
    Invalid,
    Aborted,
    Undefined
};

/// Whether a slot holds the original (safe) image. Other also while that is
/// not known.
enum class SlotOrigin : std::uint8_t { Other, Original };

/// What is known about the original image of the flash.
// uses-cert: stamp GOLD 5627-8E2F-819C-FF11
struct OriginalImage {
    /// Origin of each slot, by slot index.
    std::array<SlotOrigin, kOtaSlotCount> origins{};
    /// Digest appended to the image in the first original slot; empty while
    /// unknown or when no slot holds the original.
    std::optional<core::Sha256Digest> digest{};
};

}  // namespace boot
