// uses-cert: stamp-file GOLD 59AA-026D-440C-C9FD
/// @file
/// Refuses while U3 erases, else asks the driver.
#include "storage_shell/esp_flash_identity.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 216A-9FFE-B9B2-BA50
platform::PlatformResult<storage::JedecId> EspFlashIdentity::readId()
{
    if (u3_.activity() == storage::U3Activity::Erasing) {
        return std::unexpected{platform::PlatformError::Busy};
    }
    return flash_.readId();
}

}  // namespace storage_shell
