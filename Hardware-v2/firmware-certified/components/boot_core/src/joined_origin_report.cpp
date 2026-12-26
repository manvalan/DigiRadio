// uses-cert: stamp-file GOLD 5644-3F16-A7AB-E660
/// @file
/// Where the joined network is stored, once the station has an address.

#include "boot/joined_origin_report.hpp"

#include "boot/safe_copy_credentials.hpp"

namespace boot {

// uses-cert: stamp GOLD C467-6BCC-5402-860A
JoinedOriginReport::JoinedOriginReport(const OriginReportParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 9BDE-D220-6BFA-BC72
void JoinedOriginReport::tick(core::Instant<core::ms> now)
{
    static_cast<void>(now);
    if (!online()) {
        parts_.status.publishOrigin(std::nullopt);
        return;
    }
    if (seen_ != parts_.joined.generation()) {
        seen_ = parts_.joined.generation();
        origin_ = originOf(*parts_.joined.credentials());
    }
    parts_.status.publishOrigin(origin_);
}

// uses-cert: stamp GOLD CAB4-44A0-7528-CBF4
bool JoinedOriginReport::online() const
{
    const auto& joined = parts_.joined.credentials();
    return parts_.station.isConnected() && joined &&
           parts_.joined.proven() && parts_.link.carries(*joined);
}

// uses-cert: stamp GOLD 53CF-FE87-78E8-4F26
std::optional<CredentialOrigin> JoinedOriginReport::originOf(
    const WifiCredentials& network) const
{
    const auto production = parts_.production.read();
    if (production && sameNetwork(*production, network)) {
        return CredentialOrigin::Production;
    }
    const auto safe = parts_.safe.read();
    if (safe && sameNetwork(*safe, network)) {
        return CredentialOrigin::SafeCopy;
    }
    return std::nullopt;
}

}  // namespace boot
