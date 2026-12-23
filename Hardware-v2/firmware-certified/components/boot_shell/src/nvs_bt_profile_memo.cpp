// uses-cert: stamp-file GOLD FBCC-834C-6076-1E22
/// @file
/// The PROFILE to put back, in NVS.

#include "boot_shell/nvs_bt_profile_memo.hpp"

#include <array>
#include <cstdint>
#include <span>

#include "bt1058/bt_settings_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 5BF8-38D3-685B-670D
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

// uses-cert: stamp GOLD 8FBA-E6F3-513D-21C6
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
