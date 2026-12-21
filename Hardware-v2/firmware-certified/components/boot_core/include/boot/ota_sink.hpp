// uses-cert: stamp-file GOLD 5FC3-0EB1-1667-5DD0
/// @file
/// Destination of the bytes of a firmware image being received.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

namespace boot {

/// Reasons why a sink refuses or fails a call.
enum class SinkError { Rejected, StorageFailed };

/// Where the bytes of a new image go: the flash of one OTA slot.
///
/// A session calls begin() once, then write() for each block and finish()
/// once. abort() is called when the transfer is given up, after any error.
// uses-cert: stamp GOLD 39BC-50AF-3093-39A5
class IOtaSink {
public:
    /// Lets the concrete sink release its resources.
    virtual ~IOtaSink() = default;

    /// Prepares the slot to receive size bytes.
    virtual std::expected<void, SinkError> begin(std::uint8_t slot,
                                                 std::size_t size) = 0;

    /// Stores the next block of the image.
    virtual std::expected<void, SinkError> write(
        std::span<const std::uint8_t> block) = 0;

    /// Completes the image once every declared byte has been stored.
    virtual std::expected<void, SinkError> finish() = 0;

    /// Gives up the image: the slot must not be booted from this point.
    virtual void abort() noexcept = 0;
};

}  // namespace boot
