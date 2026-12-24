// uses-cert: stamp-file GOLD 4B66-DE5C-53C4-F3D3
/// @file
/// The network the ESP-IDF station is associated with.
#pragma once

#include "boot/linked_network.hpp"
#include "boot_shell/esp_ap_record_api.hpp"

namespace boot_shell {

/// Compares the network name of the access point record with that of the
/// credentials, exactly.
// uses-cert: stamp GOLD 67D9-1023-B635-1D1F
class IdfLinkedNetwork final : public boot::ILinkedNetwork {
public:
    /// Reads through the seam, which must outlive it.
    explicit IdfLinkedNetwork(const IEspApRecordApi& api) noexcept;

    /// True when the station is associated with that network name.
    [[nodiscard]] bool carries(
        const boot::WifiCredentials& credentials) const override;

private:
    const IEspApRecordApi& api_;
};

}  // namespace boot_shell
