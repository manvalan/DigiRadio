// uses-cert: stamp-file GOLD 1544-E30B-9BCA-4A09
/// @file
/// When the access point opens and closes.
#pragma once

#include <optional>

#include "boot/credential_presence.hpp"
#include "core/link_state.hpp"
#include "core/point.hpp"
#include "setup_ap/ap_state.hpp"
#include "setup_ap/setup_ap_constants.hpp"

namespace setup_ap {

/// What is known of the network at one instant.
// uses-cert: stamp GOLD CF54-46B3-CC0C-7E10
struct NetworkObservation {
    /// Whether the station is on the network.
    core::LinkState link;
    /// Whether credentials are stored.
    boot::CredentialPresence presence;
    /// Whether an update is being received.
    UpdateActivity update;
};

/// The delays of the policy.
// uses-cert: stamp GOLD DD29-8394-CC5C-1A9C
struct ApTiming {
    /// Time without the network before opening.
    core::Delay<core::ms> openAfter;
    /// Time open on a connected radio before closing.
    core::Delay<core::ms> linger;
    /// Wait after a failure before opening again.
    core::Delay<core::ms> retryAfter;
};

/// The delays of the product.
constexpr ApTiming kDefaultApTiming{kApOpenAfter, kApLinger, kApRetryAfter};

/// Decides whether to open or close the access point. It knows nothing of
/// the radio: it is given what the station does and the instant.
// uses-cert: stamp GOLD B4AC-7A0D-42C4-8390
class AccessPointPolicy {
public:
    /// Decides with these delays.
    explicit AccessPointPolicy(const ApTiming& timing) noexcept;

    /// What to do now, given the network and the state of the access point.
    [[nodiscard]] ApCommand decide(const NetworkObservation& network,
                                   ApState state,
                                   core::Instant<core::ms> now) noexcept;

    /// Records that an opening asked at this instant failed.
    void onFailure(core::Instant<core::ms> now) noexcept;

private:
    void trackLink(core::LinkState link,
                   core::Instant<core::ms> now) noexcept;
    [[nodiscard]] ApCommand decideClosed(
        const NetworkObservation& network,
        core::Instant<core::ms> now) const noexcept;
    [[nodiscard]] ApCommand decideOpen(
        core::Instant<core::ms> now) const noexcept;
    [[nodiscard]] ApCommand decideFailed(
        const NetworkObservation& network,
        core::Instant<core::ms> now) const noexcept;

    ApTiming timing_;
    std::optional<core::Instant<core::ms>> downSince_;
    std::optional<core::Instant<core::ms>> upSince_;
    std::optional<core::Instant<core::ms>> failedAt_;
};

}  // namespace setup_ap
