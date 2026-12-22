// uses-cert: stamp-file GOLD E1F1-170C-2D80-5E82
/// @file
/// Reads the MAC and names the access point.

#include "boot_shell/idf_safe_ap_name.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD F93D-C176-9935-B85B
std::expected<api::SafeApName, api::PortFailure> IdfSafeApName::name() const
{
    const auto mac = mac_.softApMac();
    if (!mac) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return api::SafeApName::ofSoftApMac(*mac);
}

}  // namespace boot_shell
