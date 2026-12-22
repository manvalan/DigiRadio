// uses-cert: stamp-file GOLD 07AE-3DC1-1B71-4EF6
/// @file
/// Port for the passphrase of the access point of this board.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

#include "boot/board_ap_constants.hpp"
#include "core/secret.hpp"

namespace boot {

/// Passphrase of the access point: zeroed when it goes away, never copied.
using BoardApPassphrase = core::Secret<kBoardApPassphraseMaxBytes>;

/// Why there is no passphrase to use.
enum class ApSecretError : std::uint8_t {
    /// The board was never given one.
    Missing,
    /// The stored or offered text breaks the rules of the passphrase.
    Invalid,
    /// The storage could not be read or written.
    StoreUnavailable,
};

/// The text as a passphrase of the board: from kBoardApPassphraseMinBytes to
/// kBoardApPassphraseMaxBytes printable ASCII bytes, Invalid otherwise.
[[nodiscard]] std::expected<BoardApPassphrase, ApSecretError>
parseBoardApPassphrase(std::string_view text) noexcept;

/// The secret written once for each board, and printed on its label.
// uses-cert: stamp GOLD 71B6-C939-130B-6F65
class IBoardApSecret {
public:
    /// Lets the concrete source release its resources.
    virtual ~IBoardApSecret() = default;

    /// The passphrase of the board, or why there is none to use.
    [[nodiscard]] virtual std::expected<BoardApPassphrase, ApSecretError>
    read() const = 0;
};

/// Where the secret of the board is written. Only the command that sets the
/// password of the board writes it.
// uses-cert: stamp GOLD 5B72-5637-E961-7745
class IBoardApSecretSink {
public:
    /// Lets the concrete sink release its resources.
    virtual ~IBoardApSecretSink() = default;

    /// Stores the passphrase and makes it durable; StoreUnavailable when it
    /// cannot, and then what is stored is not to be relied on.
    [[nodiscard]] virtual std::expected<void, ApSecretError> save(
        const BoardApPassphrase& passphrase) = 0;

    /// Removes the stored passphrase; a board with none is left as it is.
    /// StoreUnavailable when it cannot.
    [[nodiscard]] virtual std::expected<void, ApSecretError> erase() = 0;
};

}  // namespace boot
