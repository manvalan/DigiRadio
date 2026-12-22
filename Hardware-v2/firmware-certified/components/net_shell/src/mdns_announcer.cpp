// uses-cert: stamp-file GOLD 38FA-2DDB-1D90-ADCB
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

// uses-cert: stamp GOLD 705D-9B2A-2470-42BC
MdnsAnnouncer::MdnsAnnouncer(IMdnsApi& api, const MacAddress& mac)
    : api_(api), hostname_(mdnsHostname(mac))
{
}

// uses-cert: stamp GOLD 6922-E6CA-B43D-DDF6
std::expected<void, MdnsError> MdnsAnnouncer::announce()
{
    if (!api_.init()) {
        return std::unexpected(MdnsError::InitFailed);
    }
    return applyHostname()
        .and_then([this] { return publishService(); })
        .transform([this] { announced_ = true; });
}

// uses-cert: stamp GOLD 3C91-9D50-9121-E827
std::expected<void, MdnsError> MdnsAnnouncer::reannounce()
{
    return announced_ ? applyHostname() : announce();
}

// uses-cert: stamp GOLD C122-02FD-D1E4-BCDE
const std::string& MdnsAnnouncer::hostname() const noexcept
{
    return hostname_;
}

// uses-cert: stamp GOLD C2DC-869B-501D-08FA
std::expected<void, MdnsError> MdnsAnnouncer::applyHostname()
{
    if (!api_.setHostname(hostname_)) {
        return std::unexpected(MdnsError::HostnameFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 0E47-E4D2-1D63-3BA0
std::expected<void, MdnsError> MdnsAnnouncer::publishService()
{
    const MdnsService service{hostname_.c_str(), kServiceType, kServiceProto,
                              boot::kHttpPort.value().value()};
    if (!api_.addService(service)) {
        return std::unexpected(MdnsError::ServiceFailed);
    }
    return {};
}

}  // namespace net_shell
