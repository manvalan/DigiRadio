// uses-cert: stamp-file GOLD A77B-55BF-2A54-004D
/// @file
/// IExternalFlashIdentity over the device that esp_flash owns.
#pragma once

#include "storage/external_flash_identity.hpp"
#include "storage_shell/esp_flash_api.hpp"

namespace storage_shell {

/// Asks the chip that ExternalFlashAttach handed to esp_flash. Give it the
/// same calls as the attach: before a successful attach there is no device
/// and the read fails.
// uses-cert: stamp GOLD 33F3-3389-A1BF-A2ED
class EspFlashIdentity final : public storage::IExternalFlashIdentity {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD E531-779C-6DA7-2A82
    EspFlashIdentity(IEspFlashApi& flash,
                     const storage::IU3Activity& u3) noexcept
        : flash_{flash}, u3_{u3}
    {
    }

    [[nodiscard]] platform::PlatformResult<storage::JedecId> readId()
        override;

private:
    IEspFlashApi& flash_;
    const storage::IU3Activity& u3_;
};

}  // namespace storage_shell
