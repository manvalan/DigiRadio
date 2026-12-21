// uses-cert: stamp-file GOLD 03D8-7F3B-968C-2ECF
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

// uses-cert: stamp GOLD 12B8-8AB6-F18D-4CCB
radio::RadioResult<std::size_t> StoreFlashReader::read(
    std::size_t offset, std::span<std::uint8_t> out) const
{
    // Written as a subtraction so that no offset can wrap the sum.
    if (offset > radio::kStoreSize || out.size() > radio::kStoreSize - offset) {
        return std::unexpected(radio::RadioError::BadArgument);
    }
    const auto address =
        static_cast<std::uint32_t>(radio::kStoreFlashOffset + offset);
    static_cast<void>(chip_.readChip(address, out));
    return out.size();
}

}  // namespace radio_shell
