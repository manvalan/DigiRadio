// uses-cert: stamp-file GOLD 1905-5F43-4262-F977
/// @file
/// Reads the MAC and names the access point.

#include "boot_shell/idf_safe_ap_name.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD DEAF-AD41-9326-186E
std::expected<api::SafeApName, api::PortFailure> IdfSafeApName::name() const
{
    const auto mac = mac_.softApMac();
    if (!mac) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return api::SafeApName::ofSoftApMac(*mac);
}

}  // namespace boot_shell
