// uses-cert: stamp-file GOLD AF42-049C-3B88-D9A2
/// @file
/// Passphrase of the access point.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

#include "boot/wifi_constants.hpp"
#include "core/secret.hpp"

namespace setup_ap {

/// The secret text of the access point, zeroed when it is destroyed.
using ApSecret = core::Secret<boot::kWifiPassphraseMaxBytes>;

/// Why a text is refused as a passphrase.
enum class ApPassphraseError : std::uint8_t {
    /// Shorter than WPA2 allows.
    TooShort,
    /// Longer than WPA2 allows.
    TooLong
};

/// A WPA2 passphrase that is valid by construction, so an access point can
/// never be opened without one.
// uses-cert: stamp GOLD 3E1F-9962-B608-1594
class ApPassphrase {
public:
    /// Copies the text into a secret when its length fits WPA2.
    [[nodiscard]] static std::expected<ApPassphrase, ApPassphraseError> make(
        std::string_view text) noexcept;

    /// The secret, for the radio driver only.
    [[nodiscard]] const ApSecret& secret() const noexcept;

private:
    explicit ApPassphrase(ApSecret secret) noexcept;

    ApSecret secret_;
};

}  // namespace setup_ap
