// uses-cert: stamp-file GOLD 1D0A-C60B-7BED-FCA4
/// @file
/// JSON of GET /api/system/version.
#pragma once

#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "api/running_image.hpp"
#include "api/safe_ap_name.hpp"
#include "api/safe_network_status.hpp"
#include "api/site_approval_status.hpp"
#include "api/trial_progress.hpp"
#include "boot/slot_state.hpp"
#include "core/id_ranges.hpp"
#include "core/ids.hpp"

namespace api {

/// What the answer says about one OTA slot.
// uses-cert: stamp GOLD E0F3-4A72-FF92-61DB
struct SlotReading {
    /// State of its image; empty when it cannot be read.
    std::optional<boot::SlotState> state;
    /// Whether it holds the original image.
    boot::SlotOrigin origin;
};

/// What the answer says about the OTA slots.
// uses-cert: stamp GOLD 752C-9CF1-87D2-702F
struct SlotsView {
    /// Slot of the next boot; empty when it cannot be read.
    std::optional<core::SlotIndex> boot;
    /// Each slot, by slot index.
    std::array<SlotReading, boot::kOtaSlotCount> slots;
    /// Digest appended to the original image; empty while unknown.
    std::optional<core::Sha256Digest> originalDigest;
};

/// What the version answer says.
// uses-cert: stamp GOLD B0B3-BF2D-AF50-A3BB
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
    /// The OTA slots.
    SlotsView slots;
};

/// {"board","project","version","sha256","elf_sha256","slot","trial","ip",
/// "safe_ap","trial_audio_s","trial_required_s","checks_pending",
/// "site_approval","safe_network","safe_network_reason","features",
/// "boot_slot","slots","safe_sha256"}.
/// sha256 is the digest appended to the running image, elf_sha256
/// information only; ip is null while the station has no address,
/// trial_audio_s once confirmed. site_approval is "not_checked", "approved",
/// "not_listed", "unreachable" or "invalid". safe_network is "copied" or
/// "not_copied"; safe_network_reason is null when copied, else "not_tried",
/// "ssid_too_long", "key_is_hex64", "store_failed" or "value_not_copyable".
/// boot_slot is "ota_0" or "ota_1", or null when it cannot be read. slots
/// holds {"name","state","original"} per OTA slot: state is "new",
/// "pending", "valid", "invalid", "aborted" or "undefined", or null when the
/// OTA data cannot say. safe_sha256 is the digest appended to the original
/// image, null while unknown or without an original.
[[nodiscard]] std::string serializeVersion(
    const VersionAnswer& answer,
    std::span<const std::string_view> features);

}  // namespace api
