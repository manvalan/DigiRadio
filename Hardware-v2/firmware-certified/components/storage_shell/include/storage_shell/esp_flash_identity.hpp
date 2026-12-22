// uses-cert: stamp-file GOLD 4585-1542-FEE2-13B3
/// @file
/// IExternalFlashIdentity over the device that esp_flash owns.
#pragma once

#include "storage/external_flash_identity.hpp"
#include "storage_shell/esp_flash_api.hpp"

namespace storage_shell {

/// Asks the chip that ExternalFlashAttach handed to esp_flash. Give it the
/// same calls as the attach: before a successful attach there is no device
/// and the read fails.
// uses-cert: stamp GOLD 42DD-9015-75F6-9A08
class EspFlashIdentity final : public storage::IExternalFlashIdentity {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD D1C2-5CF9-4AF8-BC71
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
