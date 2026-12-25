// uses-cert: stamp-file GOLD AFA7-E7B3-3152-98B8
/// @file
/// JSON of GET /api/system/version.
#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "api/page_source_status.hpp"
#include "api/running_image.hpp"
#include "api/safe_ap_name.hpp"
#include "api/safe_network_status.hpp"
#include "api/site_approval_status.hpp"
#include "api/trial_progress.hpp"
#include "core/ids.hpp"

namespace api {

/// What the version answer says.
// uses-cert: stamp GOLD 43A2-F0E5-ACA4-0CC7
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
    /// Where the radio page comes from; nothing while it is not reported.
    std::optional<PageSourceView> page;
};

/// {"board","project","version","sha256","elf_sha256","slot","trial","ip",
/// "safe_ap","trial_audio_s","trial_required_s","checks_pending",
/// "site_approval","safe_network","safe_network_reason","page_source",
/// "page_source_reason","page_tag","features"}.
/// sha256 is the digest appended to the running image, elf_sha256
/// information only; ip is null while the station has no address,
/// trial_audio_s once confirmed. site_approval is "not_checked", "approved",
/// "not_listed", "unreachable" or "invalid". safe_network is "copied" or
/// "not_copied"; safe_network_reason is null when copied, else "not_tried",
/// "ssid_too_long", "key_is_hex64", "store_failed" or "value_not_copyable".
/// page_source is "u3" or "internal", page_source_reason null for u3, else
/// "loading", "no_volume", "not_found", "read_error", "envelope" or
/// "too_large", page_tag the eight hex digits of the page's ETag; all three
/// are null while the page source is not reported.
[[nodiscard]] std::string serializeVersion(
    const VersionAnswer& answer,
    std::span<const std::string_view> features);

}  // namespace api
