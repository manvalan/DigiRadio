// uses-cert: stamp-file GOLD 0D75-6F66-F56B-7B97
/// @file
/// The rules of the access point passphrase of the board.

#include "boot/board_ap_secret.hpp"

#include <algorithm>

#include "core/secret.hpp"

namespace boot {

namespace {

/// True for a printable ASCII byte.
// uses-cert: stamp GOLD 3932-3F4E-83F1-4501
bool isPrintable(char byte) noexcept
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= kBoardApFirstByte && value <= kBoardApLastByte;
}

}  // namespace

// uses-cert: stamp GOLD D995-73FB-A414-B6B7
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
