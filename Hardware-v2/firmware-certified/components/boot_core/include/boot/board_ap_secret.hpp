// uses-cert: stamp-file GOLD 05A9-CD42-34A2-7B46
/// @file
/// Port for the passphrase of the access point of this board.
#pragma once

#include <expected>

#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "core/secret.hpp"

namespace boot {

/// Passphrase of the access point: zeroed when it goes away, never copied.
using BoardApPassphrase = core::Secret<kWifiPassphraseMaxBytes>;

/// The secret written once for each board, and printed on its label.
// uses-cert: stamp GOLD F769-8803-9678-C2A7
class IBoardApSecret {
public:
    /// Lets the concrete source release its resources.
    virtual ~IBoardApSecret() = default;

    /// The passphrase, within the WPA2 lengths; PassphraseMissing when the
    /// board has none, PassphraseTooShort or PassphraseTooLong when the
    /// stored one is refused, StoreUnavailable when it cannot be read.
    [[nodiscard]] virtual std::expected<BoardApPassphrase, CredError> read()
        const = 0;
};

}  // namespace boot
