// uses-cert: stamp-file GOLD AE64-0BD7-8B2E-3029
/// @file
/// CRC-32/IEEE computed over data that arrives in pieces.
#pragma once

#include <cstdint>
#include <span>

#include "storage/crc32_constants.hpp"

namespace storage {

/// Running CRC-32 of all the bytes given so far.
// uses-cert: stamp GOLD 75A5-87D1-D8F0-B807
class Crc32 {
public:
    /// Adds the bytes after the ones already given.
    void update(std::span<const std::uint8_t> data) noexcept;

    /// CRC of the bytes given so far; 0 when there are none.
    [[nodiscard]] std::uint32_t value() const noexcept;

private:
    std::uint32_t register_{kCrc32Init};
};

}  // namespace storage
