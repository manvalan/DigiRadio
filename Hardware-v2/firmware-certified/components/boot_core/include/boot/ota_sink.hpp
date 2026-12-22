// uses-cert: stamp-file GOLD 20A8-C282-C84A-4D5B
/// @file
/// Destination of the bytes of a firmware image being received.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/slot_info.hpp"
#include "core/quantity.hpp"

namespace boot {

/// Reasons why a sink refuses or fails a call.
enum class SinkError { Rejected, StorageFailed };

/// Where the bytes of a new image go: the flash of one OTA slot.
///
/// A session calls begin() once, then write() for each block and finish()
/// once. abort() is called when the transfer is given up, after any error.
// uses-cert: stamp GOLD FC24-DB23-FF77-B2F7
class IOtaSink {
public:
    /// Lets the concrete sink release its resources.
    virtual ~IOtaSink() = default;

    /// Prepares the slot to receive an image of the given size.
    virtual std::expected<void, SinkError> begin(
        SlotNumber slot, core::Size<core::bytes> size) = 0;

    /// Stores the next block of the image.
    virtual std::expected<void, SinkError> write(
        std::span<const std::uint8_t> block) = 0;

    /// Completes the image once every declared byte has been stored.
    virtual std::expected<void, SinkError> finish() = 0;

    /// Gives up the image: the slot must not be booted from this point.
    virtual void abort() noexcept = 0;
};

}  // namespace boot
