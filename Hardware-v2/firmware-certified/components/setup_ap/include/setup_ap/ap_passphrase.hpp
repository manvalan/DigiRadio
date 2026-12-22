// uses-cert: stamp-file GOLD 8B3D-8093-A823-A99B
/// @file
/// Passphrase of the access point.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

#include "boot/board_ap_secret.hpp"
#include "boot/wifi_constants.hpp"

namespace setup_ap {

/// Why a text is refused as a passphrase.
enum class ApPassphraseError : std::uint8_t {
    /// Shorter than WPA2 allows.
    TooShort,
    /// Longer than WPA2 allows.
    TooLong
};

/// A WPA2 passphrase that is valid by construction, so an access point can
/// never be opened without one.
// uses-cert: stamp GOLD 04EF-18F2-559E-F720
class ApPassphrase {
public:
    /// Copies the text into a secret when its length fits WPA2.
    [[nodiscard]] static std::expected<ApPassphrase, ApPassphraseError> make(
        std::string_view text) noexcept;

    /// The secret, for the radio driver only.
    [[nodiscard]] const boot::BoardApPassphrase& secret() const noexcept;

private:
    explicit ApPassphrase(boot::BoardApPassphrase secret) noexcept;

    boot::BoardApPassphrase secret_;
};

}  // namespace setup_ap
