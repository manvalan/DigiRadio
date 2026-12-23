// uses-cert: stamp-file GOLD 2109-77AE-CD6F-418B
/// @file
/// Limits of the safe image and comparison of two networks.

#include "boot/safe_copy_credentials.hpp"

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
// uses-cert: stamp GOLD D2EB-79BA-4A60-6101
MirrorOutcome refused(CredError error) noexcept
{
    static_cast<void>(error);
    return MirrorOutcome::TooLong;
}

}  // namespace

// uses-cert: stamp GOLD E18C-25B5-D60E-729F
std::expected<SafeCopyCredentials, MirrorOutcome> SafeCopyCredentials::make(
    std::string_view ssid, std::string_view password)
{
    if (!safeName(ssid) || !safePassword(password)) {
        return std::unexpected(MirrorOutcome::TooLong);
    }
    return WifiCredentials::create(ssid, password)
        .transform_error(refused)
        .transform([](WifiCredentials network) {
            return SafeCopyCredentials(std::move(network));
        });
}

// uses-cert: stamp GOLD AD99-CCDF-03FD-179E
const WifiCredentials& SafeCopyCredentials::network() const noexcept
{
    return network_;
}

// uses-cert: stamp GOLD 719E-6A0F-5806-CA0F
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
