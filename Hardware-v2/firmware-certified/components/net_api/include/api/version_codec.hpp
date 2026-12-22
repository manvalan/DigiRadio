// uses-cert: stamp-file GOLD C459-E9A1-F9A0-CABB
/// @file
/// JSON of GET /api/system/version.
#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "api/running_image.hpp"
#include "api/safe_ap_name.hpp"
#include "api/site_approval_status.hpp"
#include "api/trial_progress.hpp"
#include "core/ids.hpp"

namespace api {

/// What the version answer says.
// uses-cert: stamp GOLD 338B-98D7-01B3-D5D9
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
};

/// {"board","project","version","sha256","elf_sha256","slot","trial","ip",
/// "safe_ap","trial_audio_s","trial_required_s","checks_pending",
/// "site_approval","features"}; sha256 is the digest appended to the running
/// image, elf_sha256 information only; ip is null while the station has no
/// address, trial_audio_s
/// once confirmed. site_approval is "not_checked", "approved", "not_listed",
/// "unreachable" or "invalid".
[[nodiscard]] std::string serializeVersion(
    const VersionAnswer& answer,
    std::span<const std::string_view> features);

}  // namespace api
