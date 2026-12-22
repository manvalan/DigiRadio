// uses-cert: stamp-file GOLD C156-4000-CF39-4253
/// @file
/// Translation of store offsets into flash addresses.

#include "radio_shell/store_flash_reader.hpp"

#include "boot_shell/esp_constants.hpp"
#include "radio/image_store_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 5610-0EC8-BD33-34D5
StoreFlashReader::StoreFlashReader(const IFlashChipApi& chip) noexcept
    : chip_(chip)
{
}

// uses-cert: stamp GOLD 7420-0A67-403C-4507
radio::RadioResult<std::size_t> StoreFlashReader::read(
    std::size_t offset, std::span<std::uint8_t> out) const
{
    // Written as a subtraction so that no offset can wrap the sum.
    if (offset > radio::kStoreSize || out.size() > radio::kStoreSize - offset) {
        return std::unexpected(radio::RadioError::BadArgument);
    }
    const auto address =
        static_cast<std::uint32_t>(radio::kStoreFlashOffset + offset);
    if (chip_.readChip(address, out) != boot_shell::kEspOk) {
        return std::unexpected(radio::RadioError::Bus);
    }
    return out.size();
}

}  // namespace radio_shell
