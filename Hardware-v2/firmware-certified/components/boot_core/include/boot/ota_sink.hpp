// uses-cert: stamp-file GOLD 167E-5058-D3DD-F07E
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
enum class SinkError { Rejected, StorageFailed, RecoveryInstalling };

/// Where the bytes of a new image go: the flash of one OTA slot.
///
/// A session calls begin() once, then write() for each block and finish()
/// once. abort() is called when the transfer is given up, after any error.
// uses-cert: stamp GOLD 2371-2931-7D0A-16FB
class IOtaSink {
public:
    /// Lets the concrete sink release its resources.
    virtual ~IOtaSink() = default;

    /// Whether an image may be offered now; RecoveryInstalling while the
    /// installer of the recovery image is at work. Asked of the outermost
    /// sink, before the slots are read.
    // uses-cert: stamp GOLD 431F-C1C3-7C64-BB4D
    [[nodiscard]] virtual std::expected<void, SinkError> ready() const
    {
        return {};
    }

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
