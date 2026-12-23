// uses-cert: stamp-file GOLD F597-6162-6F0B-735F
/// @file
/// Values of the tests of the slot states, as ESP-IDF numbers them.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <utility>

#include "boot/slot_state.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell_test {

/// An image state code of ESP-IDF and the state it stands for.
using StateRow =
    std::pair<boot_shell::EspCode, std::optional<boot::SlotState>>;

/// Every code of esp_ota_img_states_t, then codes that ESP-IDF has not.
inline constexpr std::array<StateRow, 8> kStateRows{{
    {0, boot::SlotState::New},
    {1, boot::SlotState::Pending},
    {2, boot::SlotState::Valid},
    {3, boot::SlotState::Invalid},
    {4, boot::SlotState::Aborted},
    {static_cast<boot_shell::EspCode>(0xFFFFFFFFU),
     boot::SlotState::Undefined},
    {5, std::nullopt},
    {100, std::nullopt},
}};

/// ESP-IDF code of an image that is valid.
inline constexpr boot_shell::EspCode kValidCode = 2;

/// Subtype of a factory partition, which is no OTA slot.
inline constexpr std::uint8_t kFactorySubtype = 0x00;

/// Subtype of the third OTA partition, which this board has not.
inline constexpr std::uint8_t kThirdOtaSubtype = 0x12;

}  // namespace boot_shell_test
