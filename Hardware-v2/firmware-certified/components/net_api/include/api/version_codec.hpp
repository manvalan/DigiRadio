// uses-cert: stamp-file GOLD 436C-33D0-89B1-2E47
/// @file
/// JSON of GET /api/system/version.
#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "api/running_image.hpp"
#include "api/safe_ap_name.hpp"
#include "api/trial_progress.hpp"
#include "core/ids.hpp"

namespace api {

/// What the version answer says.
// uses-cert: stamp GOLD 8EE5-28DA-5792-E84A
struct VersionAnswer {
    /// The running image.
    RunningImageView image;
    /// The address of the station, when it has one.
    std::optional<core::Ipv4Address> address;
    /// The network of the safe image.
    SafeApName safeAp;
    /// The trial; nothing once the image is confirmed.
    std::optional<TrialProgressView> trial;
};

/// {"board","project","version","sha256","slot","trial","ip","safe_ap",
/// "trial_audio_s","trial_required_s","checks_pending","features"}; ip is
/// null while the station has no address, trial_audio_s once confirmed.
[[nodiscard]] std::string serializeVersion(
    const VersionAnswer& answer,
    std::span<const std::string_view> features);

}  // namespace api
