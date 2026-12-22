// uses-cert: stamp-file GOLD EC97-222E-40A2-9CA8
/// @file
/// A flash chip that holds the fake image store where the board keeps it.
#pragma once

#include <cstdint>
#include <span>

#include "../radio_core/fake_flash_reader.hpp"
#include "boot_shell/esp_constants.hpp"
#include "core/flash_map.hpp"
#include "radio_shell/flash_chip_api.hpp"

namespace radio_shell_test {

/// Serves the store of the legacy firmware at its flash address.
// uses-cert: stamp GOLD E32C-0AD3-9DF3-45EF
class StoreChipApi final : public radio_shell::IFlashChipApi {
public:
    /// Reads of the store, by absolute address.
    // uses-cert: stamp GOLD 0344-C091-1DED-64AC
    [[nodiscard]] boot_shell::EspCode readChip(
        core::FlashOffset address,
        std::span<std::uint8_t> out) const override
    {
        const auto got = store.read(
            radio::StoreOffset{address - core::kImageStoreRegion.start()},
            out);
        return got ? boot_shell::kEspOk : boot_shell::kEspOk + 1;
    }

    /// The store.
    radio_test::FakeFlashReader store;
};

}  // namespace radio_shell_test
