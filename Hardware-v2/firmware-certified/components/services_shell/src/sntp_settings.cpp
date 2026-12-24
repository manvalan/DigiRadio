// uses-cert: stamp-file GOLD F3E9-FEC6-92F7-E45A
/// @file
/// Settings of the time servers.

#include "svc_shell/sntp_settings.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD C212-2271-8C89-4656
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

// uses-cert: stamp GOLD AF0D-C52B-2C98-3306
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
