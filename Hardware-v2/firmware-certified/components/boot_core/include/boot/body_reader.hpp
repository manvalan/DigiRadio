// uses-cert: stamp-file GOLD F37B-03B2-10CD-0DAA
/// @file
/// Interface that reads the body of an HTTP request one block at a time.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/boot_error.hpp"
#include "core/quantity.hpp"

namespace boot {

/// Reads a request body block by block, so that a firmware image never has
/// to fit in memory. readChunk() advances the body and fills the block that
/// chunk() returns until the next read.
// uses-cert: stamp GOLD 28CE-E6DF-D214-B227
class IBodyReader {
public:
    /// Lets the concrete reader release its resources.
    virtual ~IBodyReader() = default;

    /// Declared length of the body, from the request header.
    [[nodiscard]] virtual core::Size<core::bytes> contentLength() const = 0;

    /// Reads the next block of the body into the reader's own storage.
    [[nodiscard]] virtual std::expected<void, BootError> readChunk() = 0;

    /// Block read by the last readChunk(), empty before the first read.
    [[nodiscard]] virtual std::span<const std::uint8_t> chunk() const = 0;

    /// True once every declared byte has been read.
    [[nodiscard]] virtual bool atEnd() const = 0;
};

}  // namespace boot
