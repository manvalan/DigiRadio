// uses-cert: stamp-file GOLD AC65-AA51-7B3C-78B5
/// @file
/// Name of the radio and the steps of its announcement.

#include "net_shell/mdns_announcer.hpp"

#include <expected>
#include <span>
#include <string>

#include "boot/http_constants.hpp"

namespace net_shell {

// uses-cert: stamp GOLD 117C-6A73-AFCA-18BE
std::string mdnsHostname(const MacAddress& mac)
{
    std::string name = kHostnamePrefix;
    for (const auto byte : std::span(mac).subspan<kSuffixFirstByte>()) {
        name += kSuffixDigits[byte / kDigitBase];
        name += kSuffixDigits[byte % kDigitBase];
    }
    return name;
}

// uses-cert: stamp GOLD B5DA-7C91-7556-95BA
MdnsAnnouncer::MdnsAnnouncer(IMdnsApi& api, const MacAddress& mac)
    : api_(api), hostname_(mdnsHostname(mac))
{
}

// uses-cert: stamp GOLD 3E25-F557-8098-B5DE
std::expected<void, MdnsError> MdnsAnnouncer::announce()
{
    if (step_ == MdnsStep::Published) {
        return {};
    }
    return start()
        .and_then([this] { return applyHostname(); })
        .and_then([this] { return publishService(); })
        .transform([this] { step_ = MdnsStep::Published; });
}

/// Starts the responder, only the first time.
// uses-cert: stamp GOLD F00C-8730-6B69-AE34
std::expected<void, MdnsError> MdnsAnnouncer::start()
{
    if (step_ != MdnsStep::Idle) {
        return {};
    }
    if (!api_.init()) {
        return std::unexpected(MdnsError::InitFailed);
    }
    step_ = MdnsStep::Started;
    return {};
}

// uses-cert: stamp GOLD 25D4-E763-18E6-A34E
bool MdnsAnnouncer::published() const noexcept
{
    return step_ == MdnsStep::Published;
}

// uses-cert: stamp GOLD 9CB5-CC53-670D-6431
const std::string& MdnsAnnouncer::hostname() const noexcept
{
    return hostname_;
}

// uses-cert: stamp GOLD 22CC-3892-D881-22C0
std::expected<void, MdnsError> MdnsAnnouncer::applyHostname()
{
    if (!api_.setHostname(hostname_)) {
        return std::unexpected(MdnsError::HostnameFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 49A7-DD56-B0CF-7687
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
