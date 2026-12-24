// uses-cert: stamp-file GOLD 721C-0B84-AAD2-D418
/// @file
/// JSON of GET /api/system/version.
#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "api/running_image.hpp"
#include "api/safe_ap_name.hpp"
#include "api/safe_network_status.hpp"
#include "api/site_approval_status.hpp"
#include "api/trial_progress.hpp"
#include "core/ids.hpp"

namespace api {

/// What the version answer says.
// uses-cert: stamp GOLD E8C5-CE4A-3D9B-0CF6
struct VersionAnswer {
    /// The running image.
    RunningImageView image;
    /// The address of the station, when it has one.
    std::optional<core::Ipv4Address> address;
    /// The network of the safe image.
    SafeApName safeAp;
    /// The trial; nothing once the image is confirmed.
    std::optional<TrialProgressView> trial;
    /// What the release site last answered.
    SiteApprovalOutcome siteApproval;
    /// Whether the safe image has the home network.
    SafeNetworkState safeNetwork;
};

/// {"board","project","version","sha256","elf_sha256","slot","trial","ip",
/// "safe_ap","trial_audio_s","trial_required_s","checks_pending",
/// "site_approval","safe_network","safe_network_reason","features"}.
/// sha256 is the digest appended to the running image, elf_sha256
/// information only; ip is null while the station has no address,
/// trial_audio_s once confirmed. site_approval is "not_checked", "approved",
/// "not_listed", "unreachable" or "invalid". safe_network is "copied" or
/// "not_copied"; safe_network_reason is null when copied, else "not_tried",
/// "ssid_too_long", "key_is_hex64", "store_failed" or "value_not_copyable".
[[nodiscard]] std::string serializeVersion(
    const VersionAnswer& answer,
    std::span<const std::string_view> features);

}  // namespace api
