// uses-cert: stamp-file GOLD 35DB-49F8-16F5-0BEA
/// @file
/// Limits of the safe image and comparison of two networks.

#include "boot/safe_copy_credentials.hpp"

#include <optional>
#include <utility>

#include "boot/safe_mirror_constants.hpp"

namespace boot {

namespace {

/// True when a NUL byte would end the stored text early.
// uses-cert: stamp GOLD 66DD-3EEE-FE23-4F6C
bool holdsNul(std::string_view text) noexcept
{
    return text.find('\0') != std::string_view::npos;
}

/// True for a name the safe image reads whole.
// uses-cert: stamp GOLD 6B3A-437A-C5C9-46E3
bool safeName(std::string_view ssid) noexcept
{
    return !ssid.empty() && ssid.size() <= kSafeImageSsidMaxBytes &&
           !holdsNul(ssid);
}

/// True for no password, or one the safe image reads whole.
// uses-cert: stamp GOLD CE5D-4CBE-734C-DCA0
bool safePassword(std::string_view password) noexcept
{
    if (password.empty()) {
        return true;
    }
    return password.size() >= kWifiPassphraseMinBytes &&
           password.size() <= kSafeImagePassMaxBytes && !holdsNul(password);
}

/// Any refusal of the station rules is one the safe image would not take.
// uses-cert: stamp GOLD 03D7-D9D5-CA52-36F6
MirrorOutcome refused(CredError error) noexcept
{
    static_cast<void>(error);
    return MirrorOutcome::Unfit;
}

/// Why the safe image cannot take the network, none when it can. The name
/// is told before the key.
// uses-cert: stamp GOLD FB99-CB38-CE13-AEDC
std::optional<MirrorOutcome> unfitness(std::string_view ssid,
                                       std::string_view password) noexcept
{
    if (ssid.size() > kSafeImageSsidMaxBytes) {
        return MirrorOutcome::SsidTooLong;
    }
    if (password.size() == kWifiPskHexDigits) {
        return MirrorOutcome::KeyIsHex64;
    }
    if (!safeName(ssid) || !safePassword(password)) {
        return MirrorOutcome::Unfit;
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 99BF-040A-F894-E3B4
std::expected<SafeCopyCredentials, MirrorOutcome> SafeCopyCredentials::make(
    std::string_view ssid, std::string_view password)
{
    if (const auto why = unfitness(ssid, password)) {
        return std::unexpected(*why);
    }
    return WifiCredentials::create(ssid, password)
        .transform_error(refused)
        .transform([](WifiCredentials network) {
            return SafeCopyCredentials(std::move(network));
        });
}

// uses-cert: stamp GOLD 3981-8BB4-73A0-4B78
const WifiCredentials& SafeCopyCredentials::network() const noexcept
{
    return network_;
}

// uses-cert: stamp GOLD 5CFE-D12A-A020-5AD8
SafeCopyCredentials::SafeCopyCredentials(WifiCredentials network) noexcept
    : network_(std::move(network))
{
}

// uses-cert: stamp GOLD 8A64-DC3C-481B-5181
bool sameNetwork(const WifiCredentials& left,
                 const WifiCredentials& right) noexcept
{
    return left.ssid() == right.ssid() &&
           left.password().reveal() == right.password().reveal();
}

}  // namespace boot
