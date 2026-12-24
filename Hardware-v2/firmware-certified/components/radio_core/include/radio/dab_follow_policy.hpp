// uses-cert: stamp-file GOLD 5DFF-0D29-3AA4-1E46
/// @file
/// The decisions of DAB following.
#pragma once

#include <optional>

#include "radio/dab_ids.hpp"
#include "radio/dab_signal.hpp"
#include "radio/follow_constants.hpp"
#include "radio/hunt_gate.hpp"

namespace radio {

/// When a DAB service is lost, and when its linking is to be read.
// uses-cert: stamp GOLD 3724-269A-D774-A8D1
class DabFollowPolicy {
public:
    /// Notes what plays; another service starts over.
    void track(std::optional<DabServiceId> service,
               core::Instant<core::ms> now) noexcept;

    /// Takes one measure of the ensemble on air.
    void observe(const DabSignal& signal) noexcept;

    /// Whether to search now.
    [[nodiscard]] HuntNeed need(core::Instant<core::ms> now) const noexcept;

    /// A search has ended.
    void hunted(core::Instant<core::ms> now) noexcept;

    /// Whether the linking is missing or old.
    [[nodiscard]] bool wantsLinks(core::Instant<core::ms> now) const noexcept;

    /// The linking was read now.
    void linksRead(core::Instant<core::ms> now) noexcept;

private:
    HuntGate gate_{{kDabSettle, kDabCooldown}};
    std::optional<DabServiceId> service_{};
    std::optional<core::Instant<core::ms>> readAt_{};
};

/// Whether the ensemble is received at least this well.
[[nodiscard]] bool isReceived(const DabSignal& signal,
                              core::Ratio<core::percent> least) noexcept;

}  // namespace radio
