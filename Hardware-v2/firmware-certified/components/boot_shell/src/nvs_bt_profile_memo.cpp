// uses-cert: stamp-file GOLD D130-B6D1-3869-30EA
/// @file
/// The PROFILE to put back, in NVS.

#include "boot_shell/nvs_bt_profile_memo.hpp"

#include <array>
#include <cstdint>
#include <span>

#include "bt1058/bt_settings_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 4C5C-51CF-A8CE-F4E6
std::expected<void, bt1058::BtMemoError> NvsBtProfileMemo::keep(
    std::string_view value)
{
    std::array<std::uint8_t, bt1058::kBtProfileValueMax> buffer{};
    const auto stored = blobs_.read(kBtProfilePrevKey, buffer);
    if (!stored) {
        return std::unexpected(bt1058::BtMemoError::Storage);
    }
    if (stored->has_value()) {
        return {};
    }
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(value.data());
    if (!blobs_.write(kBtProfilePrevKey, std::span(bytes, value.size()))) {
        return std::unexpected(bt1058::BtMemoError::Storage);
    }
    return {};
}

// uses-cert: stamp GOLD 7A1F-3CE6-6C1A-A405
std::string NvsBtProfileMemo::kept() const
{
    std::array<std::uint8_t, bt1058::kBtProfileValueMax> buffer{};
    const auto stored = blobs_.read(kBtProfilePrevKey, buffer);
    if (!stored || !stored->has_value()) {
        return {};
    }
    return std::string(buffer.begin(), buffer.begin() + **stored);
}

}  // namespace boot_shell
