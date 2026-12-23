// uses-cert: stamp-file GOLD 2F49-363E-AEE5-E914
/// @file
/// Refuses while U3 erases, else asks the driver.
#include "storage_shell/esp_flash_identity.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 3DD3-128C-E92A-0F60
platform::PlatformResult<storage::JedecId> EspFlashIdentity::readId()
{
    if (u3_.activity() == storage::U3Activity::Erasing) {
        return std::unexpected{platform::PlatformError::Busy};
    }
    return flash_.readId();
}

}  // namespace storage_shell
