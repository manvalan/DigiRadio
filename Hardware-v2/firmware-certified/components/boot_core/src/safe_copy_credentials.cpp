// uses-cert: stamp-file GOLD 955D-FEE3-6A17-3E52
/// @file
/// Limits of the safe image and comparison of two networks.

#include "boot/safe_copy_credentials.hpp"

#include <optional>
#include <utility>

#include "boot/safe_mirror_constants.hpp"

namespace boot {

namespace {

/// True when a NUL byte would end the stored text early.
// uses-cert: stamp GOLD 83C1-CD8D-ABF8-52AB
bool holdsNul(std::string_view text) noexcept
{
    return text.find('\0') != std::string_view::npos;
}

/// True for a name the safe image reads whole.
// uses-cert: stamp GOLD DA9C-DAE3-C082-4CAB
bool safeName(std::string_view ssid) noexcept
{
    return !ssid.empty() && ssid.size() <= kSafeImageSsidMaxBytes &&
           !holdsNul(ssid);
}

/// True for no password, or one the safe image reads whole.
// uses-cert: stamp GOLD DEDB-69EA-EF86-3AF5
bool safePassword(std::string_view password) noexcept
{
    if (password.empty()) {
        return true;
    }
    return password.size() >= kWifiPassphraseMinBytes &&
           password.size() <= kSafeImagePassMaxBytes && !holdsNul(password);
}

/// Any refusal of the station rules is one the safe image would not take.
// uses-cert: stamp GOLD 7132-1877-E114-C09C
MirrorOutcome refused(CredError error) noexcept
{
    static_cast<void>(error);
    return MirrorOutcome::Unfit;
}

/// Why the safe image cannot take the network, none when it can. The name
/// is told before the key.
// uses-cert: stamp GOLD 6B25-51A9-9A49-2CDF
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

// uses-cert: stamp GOLD 601D-4B1E-1163-9700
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

// uses-cert: stamp GOLD FBB2-E523-5F3A-9C38
const WifiCredentials& SafeCopyCredentials::network() const noexcept
{
    return network_;
}

// uses-cert: stamp GOLD 02AE-139E-CC1F-DA29
SafeCopyCredentials::SafeCopyCredentials(WifiCredentials network) noexcept
    : network_(std::move(network))
{
}

// uses-cert: stamp GOLD C296-DB7F-8115-05E5
bool sameNetwork(const WifiCredentials& left,
                 const WifiCredentials& right) noexcept
{
    return left.ssid() == right.ssid() &&
           left.password().reveal() == right.password().reveal();
}

}  // namespace boot
