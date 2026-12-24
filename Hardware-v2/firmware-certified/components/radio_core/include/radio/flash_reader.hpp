// uses-cert: stamp-file GOLD B69D-79FF-C0E1-F4CD
/// @file
/// Read access to the flash region of the image store. There is no write:
/// the certified firmware only reads the store.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/radio_error.hpp"
#include "radio/store_types.hpp"

namespace radio {

/// The flash region that holds the image store.
// uses-cert: stamp GOLD AC07-A52B-EC87-8AFF
class IFlashReader {
public:
    virtual ~IFlashReader() = default;

    /// Copies bytes from an offset counted from the start of the store.
    /// Returns how many were copied, or Bus when the flash fails.
    [[nodiscard]] virtual RadioResult<std::size_t> read(
        StoreOffset offset, std::span<std::uint8_t> out) const = 0;
};

}  // namespace radio
