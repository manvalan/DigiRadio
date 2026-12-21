// uses-cert: stamp-file GOLD 4B71-E297-6711-8AE9
/// @file
/// Interface of a source of stored bytes that is read by offset.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/platform_error.hpp"

namespace storage {

/// A readable region, such as a flash partition.
// uses-cert: stamp GOLD CD89-5F60-7427-3AC1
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
