// uses-cert: stamp-file GOLD 66E9-28CE-FC2D-8644
/// @file
/// The name of the safe access point, from the chip's softAP MAC.
#pragma once

#include "api/safe_ap_name.hpp"
#include "boot_shell/esp_mac_api.hpp"

namespace boot_shell {

/// Builds the name the safe image gives its access point.
// uses-cert: stamp GOLD 6901-9952-E568-7795
class IdfSafeApName final : public api::ISafeAccessPointName {
public:
    /// Reads through the seam, which must outlive the adapter.
    // uses-cert: stamp GOLD 79CB-4DAD-B662-EF12
    explicit IdfSafeApName(const IEspMacApi& mac) noexcept : mac_(mac) {}

    /// The name; Unavailable when the chip does not say the address.
    [[nodiscard]] std::expected<api::SafeApName, api::PortFailure>
    name() const override;

private:
    const IEspMacApi& mac_;
};

}  // namespace boot_shell
