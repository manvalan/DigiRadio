// uses-cert: stamp-file GOLD 5C71-72B1-D77A-7F55
/// @file
/// Reading of the image store region of the flash.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/flash_reader.hpp"
#include "radio_shell/flash_chip_api.hpp"

namespace radio_shell {

/// The image store over the flash seam, which must outlive it. Read-only.
// uses-cert: stamp GOLD CCCE-3FCD-5ECB-F589
class StoreFlashReader final : public radio::IFlashReader {
public:
    /// Reads the chip through the given seam.
    explicit StoreFlashReader(const IFlashChipApi& chip) noexcept;

    /// Copies out.size() bytes from an offset counted from the store start.
    /// BadArgument when the read would cross the store end: nothing is read.
    /// Bus when the flash fails.
    [[nodiscard]] radio::RadioResult<std::size_t> read(
        radio::StoreOffset offset, std::span<std::uint8_t> out) const override;

private:
    const IFlashChipApi& chip_;
};

}  // namespace radio_shell
