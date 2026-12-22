// uses-cert: stamp-file GOLD 028B-7DA6-F7F6-ED22
/// @file
/// One translation of NVS codes, shared by every passphrase reader.

#include "boot_shell/passphrase_failure.hpp"

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 039B-1281-37EC-4B84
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
