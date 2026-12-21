// uses-cert: stamp-file GOLD 4CE8-213A-7DE3-39CF
/// @file
/// Name of the radio and the steps of its announcement.

#include "net_shell/mdns_announcer.hpp"

#include <expected>
#include <span>
#include <string>

#include "boot/http_constants.hpp"

namespace net_shell {

// uses-cert: stamp GOLD F360-4108-0279-A5EC
std::string mdnsHostname(const MacAddress& mac)
{
    std::string name = kHostnamePrefix;
    for (const auto byte : std::span(mac).subspan<kSuffixFirstByte>()) {
        name += kSuffixDigits[byte / kDigitBase];
        name += kSuffixDigits[byte % kDigitBase];
    }
    return name;
}

// uses-cert: stamp GOLD 9C0C-0295-92A5-40D4
MdnsAnnouncer::MdnsAnnouncer(IMdnsApi& api, const MacAddress& mac)
    : api_(api), hostname_(mdnsHostname(mac))
{
}

// uses-cert: stamp GOLD 4D46-6FF9-D24A-5729
std::expected<void, MdnsError> MdnsAnnouncer::announce()
{
    if (published_) {
        return {};
    }
    if (!api_.init()) {
        return std::unexpected(MdnsError::InitFailed);
    }
    return applyHostname()
        .and_then([this] { return publishService(); })
        .transform([this] { published_ = true; });
}

// uses-cert: stamp GOLD 4037-AA72-E30B-177C
bool MdnsAnnouncer::published() const noexcept
{
    return published_;
}

// uses-cert: stamp GOLD F47C-C2B9-0F70-EEDA
const std::string& MdnsAnnouncer::hostname() const noexcept
{
    return hostname_;
}

// uses-cert: stamp GOLD F477-D0D7-16DC-D826
std::expected<void, MdnsError> MdnsAnnouncer::applyHostname()
{
    if (!api_.setHostname(hostname_)) {
        return std::unexpected(MdnsError::HostnameFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 8A68-F3C1-3543-88A2
std::expected<void, MdnsError> MdnsAnnouncer::publishService()
{
    const MdnsService service{hostname_.c_str(), kServiceType, kServiceProto,
                              boot::kHttpPort};
    if (!api_.addService(service)) {
        return std::unexpected(MdnsError::ServiceFailed);
    }
    return {};
}

}  // namespace net_shell
