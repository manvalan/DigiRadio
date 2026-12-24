// uses-cert: stamp-file GOLD 732A-E7A8-D9E0-F73F
/// @file
/// Interface of a source of stored bytes that is read by offset.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/platform_error.hpp"

namespace storage {

/// A readable region, such as a flash partition.
// uses-cert: stamp GOLD B623-F366-25D1-211D
class IBlockReader {
public:
    /// Lets the concrete reader release its resources.
    virtual ~IBlockReader() = default;

    /// Reads from the offset into the buffer. Returns the number of bytes
    /// read, which may be fewer than the buffer holds.
    [[nodiscard]] virtual platform::PlatformResult<std::size_t> read(
        std::uint32_t offset, std::span<std::uint8_t> buffer) = 0;

protected:
    /// Only concrete readers are built, and they are not copied.
    IBlockReader() = default;
    IBlockReader(const IBlockReader&) = delete;
    IBlockReader& operator=(const IBlockReader&) = delete;
};

}  // namespace storage
