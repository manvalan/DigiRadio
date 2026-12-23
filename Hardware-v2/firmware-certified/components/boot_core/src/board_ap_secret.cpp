// uses-cert: stamp-file GOLD DDD9-E5F0-E6CC-74BB
/// @file
/// The rules of the access point passphrase of the board.

#include "boot/board_ap_secret.hpp"

#include <algorithm>

#include "core/secret.hpp"

namespace boot {

namespace {

/// True for a printable ASCII byte.
// uses-cert: stamp GOLD D1F7-22BB-4145-02A6
bool isPrintable(char byte) noexcept
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= kBoardApFirstByte && value <= kBoardApLastByte;
}

}  // namespace

// uses-cert: stamp GOLD 87BF-71AB-EFE9-5906
std::expected<BoardApPassphrase, ApSecretError> parseBoardApPassphrase(
    std::string_view text) noexcept
{
    if (text.size() < kBoardApPassphraseMinBytes ||
        !std::ranges::all_of(text, isPrintable)) {
        return std::unexpected(ApSecretError::Invalid);
    }
    // The only refusal left is a text too long for the secret.
    return BoardApPassphrase::make(text).transform_error(
        [](core::SecretError) { return ApSecretError::Invalid; });
}

}  // namespace boot
