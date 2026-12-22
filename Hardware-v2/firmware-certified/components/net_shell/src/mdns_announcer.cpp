// uses-cert: stamp-file GOLD 6CA5-01A8-99CF-3DB1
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

// uses-cert: stamp GOLD BBD0-B55E-3993-4E9B
MdnsAnnouncer::MdnsAnnouncer(IMdnsApi& api, const MacAddress& mac)
    : api_(api), hostname_(mdnsHostname(mac))
{
}

// uses-cert: stamp GOLD B87F-BF7B-60CE-84BC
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
// uses-cert: stamp GOLD 2701-C0C3-AD96-1E91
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

// uses-cert: stamp GOLD 1D14-E916-A690-087C
bool MdnsAnnouncer::published() const noexcept
{
    return step_ == MdnsStep::Published;
}

// uses-cert: stamp GOLD 28FE-D696-2F0C-F056
const std::string& MdnsAnnouncer::hostname() const noexcept
{
    return hostname_;
}

// uses-cert: stamp GOLD 819A-C1A7-1D63-9CFE
std::expected<void, MdnsError> MdnsAnnouncer::applyHostname()
{
    if (!api_.setHostname(hostname_)) {
        return std::unexpected(MdnsError::HostnameFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 73FA-92DA-9BA0-25D7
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
