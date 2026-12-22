// uses-cert: stamp-file GOLD DEE1-18EF-4926-3C8D
/// @file
/// A flash chip that holds the fake image store where the board keeps it.
#pragma once

#include <cstdint>
#include <span>

#include "../radio_core/fake_flash_reader.hpp"
#include "boot_shell/esp_constants.hpp"
#include "radio/image_store_constants.hpp"
#include "radio_shell/flash_chip_api.hpp"

namespace radio_shell_test {

/// Serves the store of the legacy firmware at its flash address.
// uses-cert: stamp GOLD 5A43-5E55-07A1-381D
class StoreChipApi final : public radio_shell::IFlashChipApi {
public:
    /// Reads of the store, by absolute address.
    // uses-cert: stamp GOLD CDA6-C485-6360-3F82
    [[nodiscard]] boot_shell::EspCode readChip(
        std::uint32_t address, std::span<std::uint8_t> out) const override
    {
        const auto got =
            store.read(address - radio::kStoreFlashOffset, out);
        return got ? boot_shell::kEspOk : boot_shell::kEspOk + 1;
    }

    /// The store.
    radio_test::FakeFlashReader store;
};

}  // namespace radio_shell_test
