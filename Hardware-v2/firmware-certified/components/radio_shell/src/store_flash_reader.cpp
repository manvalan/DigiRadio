// uses-cert: stamp-file GOLD 178E-4FB6-5BEE-8DA0
/// @file
/// Translation of store offsets into flash addresses.

#include "radio_shell/store_flash_reader.hpp"

#include "radio/image_store_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 5610-0EC8-BD33-34D5
StoreFlashReader::StoreFlashReader(const IFlashChipApi& chip) noexcept
    : chip_(chip)
{
}

// uses-cert: stamp GOLD B28C-99B0-1BB7-F663
radio::RadioResult<std::size_t> StoreFlashReader::read(
    std::size_t offset, std::span<std::uint8_t> out) const
{
    const auto address =
        static_cast<std::uint32_t>(radio::kStoreFlashOffset + offset);
    static_cast<void>(chip_.readChip(address, out));
    return out.size();
}

}  // namespace radio_shell
