// uses-cert: stamp-file GOLD C70E-A65F-C380-2AB0
/// @file
/// The linking of the service on air and where to look for it.
#pragma once

#include <optional>
#include <variant>

#include "radio/dab_channel.hpp"
#include "radio/dab_linking.hpp"
#include "radio/rds_values.hpp"

namespace radio {

/// The service, or a hard linked one, on another DAB channel.
// uses-cert: stamp GOLD F608-155E-4396-B549
struct DabCandidate {
    DabChannel channel;
    DabServiceId service{0};

    [[nodiscard]] bool operator==(const DabCandidate&) const = default;
};

/// An FM station of a PI linked to the service.
// uses-cert: stamp GOLD 6FEA-081F-5F19-7CC1
struct FmCandidate {
    FmFrequency frequency;
    RdsProgramId pi;

    [[nodiscard]] bool operator==(const FmCandidate&) const = default;
};

/// One place to try.
using FollowCandidate = std::variant<DabCandidate, FmCandidate>;

/// The places to try, the preferred first.
using FollowCandidates = FixedList<FollowCandidate, kAfMaxCandidates>;

/// Linking of one service. A different service forgets it all.
// uses-cert: stamp GOLD 3BC4-3854-3241-652A
class DabLinkStore {
public:
    /// Keeps what belongs to this service, forgets the rest.
    void forService(DabServiceId service) noexcept;

    /// Keeps the linkage sets.
    void keep(const LinkageSets& sets) noexcept;

    /// Keeps the other ensembles.
    void keep(const OtherEnsembles& ensembles) noexcept;

    /// Keeps the frequencies.
    void keep(const FrequencyEntries& frequencies) noexcept;

    /// DAB first (the same service, then hard linked ones), then FM: the
    /// PIs of the active hard RDS sets, or the service id as PI when no
    /// such set exists. The channel now tuned is left out.
    [[nodiscard]] FollowCandidates candidates(
        DabChannel current) const noexcept;

private:
    std::optional<DabServiceId> service_{};
    LinkageSets sets_{};
    OtherEnsembles ensembles_{};
    FrequencyEntries frequencies_{};
};

}  // namespace radio
