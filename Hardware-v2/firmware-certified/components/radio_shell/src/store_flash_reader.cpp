// uses-cert: stamp-file GOLD F8CF-A982-2270-BC89
/// @file
/// Translation of store offsets into flash addresses.

#include "radio_shell/store_flash_reader.hpp"

#include "boot_shell/esp_constants.hpp"
#include "core/flash_map.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD A1BF-32B9-4119-B40B
StoreFlashReader::StoreFlashReader(const IFlashChipApi& chip) noexcept
    : chip_(chip)
{
}

// uses-cert: stamp GOLD 5CF4-3DB7-8467-9BF4
radio::RadioResult<std::size_t> StoreFlashReader::read(
    radio::StoreOffset offset, std::span<std::uint8_t> out) const
{
    // Written as a subtraction so that no offset can wrap the sum.
    const auto store = static_cast<std::size_t>(
        core::kImageStoreRegion.length().value());
    const auto at = static_cast<std::size_t>(offset.fromOrigin().value());
    if (at > store || out.size() > store - at) {
        return std::unexpected(radio::RadioError::BadArgument);
    }
    const core::FlashOffset address =
        core::kImageStoreRegion.start() + offset.fromOrigin();
    if (chip_.readChip(address, out) != boot_shell::kEspOk) {
        return std::unexpected(radio::RadioError::Bus);
    }
    return out.size();
}

}  // namespace radio_shell
