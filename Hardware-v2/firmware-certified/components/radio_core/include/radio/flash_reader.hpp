// uses-cert: stamp-file GOLD 032C-A6E4-03CA-BEB0
/// @file
/// Read access to the flash region of the image store. There is no write:
/// the certified firmware only reads the store.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/radio_error.hpp"

namespace radio {

/// The flash region that holds the image store.
// uses-cert: stamp GOLD 4F0B-E352-5402-F57B
class IFlashReader {
public:
    virtual ~IFlashReader() = default;

    /// Copies bytes from an offset counted from the start of the store.
    /// Returns how many were copied, or Bus when the flash fails.
    [[nodiscard]] virtual RadioResult<std::size_t> read(
        std::size_t offset, std::span<std::uint8_t> out) const = 0;
};

}  // namespace radio
