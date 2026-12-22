// uses-cert: stamp-file GOLD C0F8-366C-0027-2EDB
/// @file
/// Settings of the time servers.

#include "svc_shell/sntp_settings.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 648C-219E-53FD-A76D
std::expected<SntpSettings, NtpServerNameError> defaultSntpSettings()
{
    const auto primary = NtpServerName::make(kNtpPrimary);
    if (!primary) {
        return std::unexpected(primary.error());
    }
    const auto secondary = NtpServerName::make(kNtpSecondary);
    if (!secondary) {
        return std::unexpected(secondary.error());
    }
    return SntpSettings{{*primary, *secondary}, NtpDhcpMode::PreferDhcp};
}

// uses-cert: stamp GOLD 0A94-7B68-F2DE-9A57
SntpPlan sntpPlanOf(const SntpSettings& settings)
{
    const bool prefersDhcp = settings.dhcp == NtpDhcpMode::PreferDhcp;
    return SntpPlan{prefersDhcp,
                    prefersDhcp,
                    prefersDhcp ? kNtpDhcpSlots : 0,
                    {settings.fixed.front().text().c_str(),
                     settings.fixed.back().text().c_str()}};
}

}  // namespace svc_shell
