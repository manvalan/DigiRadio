// uses-cert: stamp-file GOLD 5436-6BA3-13F1-D7C3
/// @file
/// One translation of NVS codes, shared by every passphrase reader.

#include "boot_shell/passphrase_failure.hpp"

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 8BE7-94C9-BEDA-A758
boot::CredError passphraseFailure(EspCode code) noexcept
{
    if (code == kEspErrNvsNotFound) {
        return boot::CredError::PassphraseMissing;
    }
    if (code == kEspErrNvsInvalidLength) {
        return boot::CredError::PassphraseTooLong;
    }
    return boot::CredError::StoreUnavailable;
}

}  // namespace boot_shell
