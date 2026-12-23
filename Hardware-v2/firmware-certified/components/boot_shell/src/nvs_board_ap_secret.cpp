// uses-cert: stamp-file GOLD 8132-B7CF-AEE1-45D6
/// @file
/// Reads, writes and removes the access point passphrase.

#include "boot_shell/nvs_board_ap_secret.hpp"

#include <cstdint>
#include <expected>
#include <span>
#include <string_view>

#include "boot_shell/shell_constants.hpp"
#include "boot_shell/wiped_text.hpp"

namespace boot_shell {

namespace {

/// What a failed blob call means for the secret of the board.
// uses-cert: stamp GOLD DD90-977B-B1BF-5507
std::unexpected<boot::ApSecretError> unavailable() noexcept
{
    return std::unexpected(boot::ApSecretError::StoreUnavailable);
}

}  // namespace

// uses-cert: stamp GOLD 78D2-7419-2727-E90E
NvsBoardApSecret::NvsBoardApSecret(NvsBlobStore& blobs) noexcept
    : blobs_(blobs)
{
}

/// A stored blob too long for the buffer breaks the rules of the passphrase.
std::expected<boot::BoardApPassphrase, boot::ApSecretError>
// uses-cert: stamp GOLD 7FBF-CF97-9F3C-8DA8
NvsBoardApSecret::read() const
{
    WipedText<kBoardApPassBufferBytes> buffer;
    const auto size = blobs_.read(kBoardApPassKey, buffer.octets());
    if (!size) {
        return std::unexpected(size.error() == BlobError::TooLarge
                                   ? boot::ApSecretError::Invalid
                                   : boot::ApSecretError::StoreUnavailable);
    }
    if (!size->has_value()) {
        return std::unexpected(boot::ApSecretError::Missing);
    }
    const std::string_view text(buffer.room().data(), **size);
    return boot::parseBoardApPassphrase(text);
}

// uses-cert: stamp GOLD 6A73-04B0-F378-D8E9
std::expected<void, boot::ApSecretError> NvsBoardApSecret::save(
    const boot::BoardApPassphrase& passphrase)
{
    const std::string_view text = passphrase.view();
    const std::span<const std::uint8_t> bytes(
        reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
    if (!blobs_.write(kBoardApPassKey, bytes)) {
        return unavailable();
    }
    return {};
}

// uses-cert: stamp GOLD 80FD-9783-A259-8F85
std::expected<void, boot::ApSecretError> NvsBoardApSecret::erase()
{
    if (!blobs_.erase(kBoardApPassKey)) {
        return unavailable();
    }
    return {};
}

}  // namespace boot_shell
