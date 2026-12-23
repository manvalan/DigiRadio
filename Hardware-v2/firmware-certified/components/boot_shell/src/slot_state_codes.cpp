// uses-cert: stamp-file GOLD DCA4-61DB-386A-7E4B
/// @file
/// Mapping of the image state codes.

#include "boot_shell/slot_state_codes.hpp"

#include <algorithm>
#include <array>

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

namespace {

/// A code and the state it stands for.
// uses-cert: stamp GOLD E67E-F61C-4B9E-F037
struct CodedState {
    /// Code of ESP-IDF.
    EspCode code;
    /// Its state.
    boot::SlotState state;
};

/// Every code of esp_ota_img_states_t.
constexpr auto kCodedStates = std::to_array<CodedState>(
    {{kEspOtaImgNew, boot::SlotState::New},
     {kEspOtaImgPendingVerify, boot::SlotState::Pending},
     {kEspOtaImgValid, boot::SlotState::Valid},
     {kEspOtaImgInvalid, boot::SlotState::Invalid},
     {kEspOtaImgAborted, boot::SlotState::Aborted},
     {kEspOtaImgUndefined, boot::SlotState::Undefined}});

}  // namespace

// uses-cert: stamp GOLD B3DE-1F4A-4466-E441
std::optional<boot::SlotState> slotStateOfCode(EspCode code) noexcept
{
    const auto* found =
        std::ranges::find(kCodedStates, code, &CodedState::code);
    if (found == kCodedStates.end()) {
        return std::nullopt;
    }
    return found->state;
}

}  // namespace boot_shell
