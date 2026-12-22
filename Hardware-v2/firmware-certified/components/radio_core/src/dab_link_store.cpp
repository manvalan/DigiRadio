// uses-cert: stamp-file GOLD 8A2E-5029-32A8-AF6F
/// @file
/// The candidates of a service, ETSI TS 103 176 stages 1 and 2.

#include "radio/dab_link_store.hpp"

#include <algorithm>

namespace radio {

namespace {

/// What the candidates are made from.
// uses-cert: stamp GOLD 980B-1A30-95BC-979A
struct Linking {
    const LinkageSets& sets;
    const OtherEnsembles& ensembles;
    const FrequencyEntries& frequencies;
};

/// Whether a set is an active hard link of this kind.
// uses-cert: stamp GOLD 94BC-7C53-D9F1-452C
bool isLinked(const LinkageSet& set, LinkKind kind) noexcept
{
    return set.kind == kind && set.activation == LinkActivation::Active &&
           set.hardness == LinkHardness::Hard;
}

/// Whether an active hard set of this kind lists the identifier.
// uses-cert: stamp GOLD 0E91-A8E1-BAAC-3A0E
bool lists(const LinkageSets& sets, LinkKind kind, std::uint32_t id) noexcept
{
    for (std::size_t at = 0; at < sets.size(); ++at) {
        const LinkageSet& set = sets.at(at);
        for (std::size_t each = 0;
             isLinked(set, kind) && each < set.ids.size(); ++each) {
            if (set.ids.at(each) == LinkId{id}) {
                return true;
            }
        }
    }
    return false;
}

/// Whether any active hard set names FM stations: without one, the link
/// is implicit; an empty one is the "dead link" that forbids FM.
// uses-cert: stamp GOLD 3A98-4302-62E1-DF67
bool namesFm(const LinkageSets& sets) noexcept
{
    for (std::size_t at = 0; at < sets.size(); ++at) {
        if (isLinked(sets.at(at), LinkKind::RdsPi)) {
            return true;
        }
    }
    return false;
}

/// Whether the ensemble carries the service (FIG 0/24).
// uses-cert: stamp GOLD 00D7-0339-8609-6EAE
bool carries(const OtherEnsembles& ensembles, FiKey ensemble) noexcept
{
    for (std::size_t at = 0; at < ensembles.size(); ++at) {
        if (ensembles.at(at).value() == ensemble.value()) {
            return true;
        }
    }
    return false;
}

/// Adds a candidate not already there.
// uses-cert: stamp GOLD 0979-7345-650B-B133
void offer(FollowCandidates& found, const FollowCandidate& one) noexcept
{
    for (std::size_t at = 0; at < found.size(); ++at) {
        if (found.at(at) == one) {
            return;
        }
    }
    static_cast<void>(found.append(one));
}

/// The service itself on the ensembles that carry it.
// uses-cert: stamp GOLD 18BE-DC12-C154-CD12
void addSame(FollowCandidates& found, const Linking& links,
             const DabCandidate& now) noexcept
{
    for (std::size_t at = 0; at < links.frequencies.size(); ++at) {
        const FrequencyEntry& entry = links.frequencies.at(at);
        const auto* channel = std::get_if<DabChannel>(&entry.target);
        if (channel != nullptr && *channel != now.channel &&
            carries(links.ensembles, entry.key)) {
            offer(found, DabCandidate{*channel, now.service});
        }
    }
}

/// One linked service on every known DAB channel but this one.
// uses-cert: stamp GOLD 355A-0D85-C1AE-D99B
void addOn(FollowCandidates& found, const Linking& links,
           const DabCandidate& linked) noexcept
{
    for (std::size_t at = 0; at < links.frequencies.size(); ++at) {
        const auto* channel =
            std::get_if<DabChannel>(&links.frequencies.at(at).target);
        if (channel != nullptr && *channel != linked.channel) {
            offer(found, DabCandidate{*channel, linked.service});
        }
    }
}

/// The other services of the active hard DAB sets.
// uses-cert: stamp GOLD E2A9-725A-0BA7-D29B
void addLinked(FollowCandidates& found, const Linking& links,
               const DabCandidate& now) noexcept
{
    for (std::size_t at = 0; at < links.sets.size(); ++at) {
        const LinkageSet& set = links.sets.at(at);
        for (std::size_t each = 0;
             isLinked(set, LinkKind::Dab) && each < set.ids.size(); ++each) {
            const DabServiceId other{set.ids.at(each).value()};
            if (other != now.service) {
                addOn(found, links, {now.channel, other});
            }
        }
    }
}

/// Whether the FM station of this PI carries the service.
// uses-cert: stamp GOLD A677-F6C1-76B7-92FB
bool isSameProgramme(const Linking& links, std::uint32_t pi,
                     DabServiceId service) noexcept
{
    if (namesFm(links.sets)) {
        return lists(links.sets, LinkKind::RdsPi, pi);
    }
    return service.value() <= kPiMask && service.value() == pi;
}

/// The FM stations of the linked PIs.
// uses-cert: stamp GOLD F774-E14E-4017-CF78
void addFm(FollowCandidates& found, const Linking& links,
           DabServiceId service) noexcept
{
    for (std::size_t at = 0; at < links.frequencies.size(); ++at) {
        const FrequencyEntry& entry = links.frequencies.at(at);
        const auto* fm = std::get_if<FmFrequency>(&entry.target);
        const auto pi = RdsProgramId::make(
            static_cast<std::uint16_t>(entry.key.value() & kPiMask));
        if (fm != nullptr && pi &&
            isSameProgramme(links, pi->value(), service)) {
            offer(found, FmCandidate{*fm, *pi});
        }
    }
}

/// Every candidate, DAB before FM.
// uses-cert: stamp GOLD A510-A2BD-E04F-5FC6
FollowCandidates candidatesFrom(const Linking& links,
                                const DabCandidate& now) noexcept
{
    FollowCandidates found;
    addSame(found, links, now);
    addLinked(found, links, now);
    addFm(found, links, now.service);
    return found;
}

}  // namespace

// uses-cert: stamp GOLD EAC2-B601-4FF0-C8AC
void DabLinkStore::forService(DabServiceId service) noexcept
{
    if (service_ != service) {
        service_ = service;
        sets_.clear();
        ensembles_.clear();
        frequencies_.clear();
    }
}

// uses-cert: stamp GOLD 4D57-0ECF-95CB-11F6
void DabLinkStore::keep(const LinkageSets& sets) noexcept
{
    sets_ = sets;
}

// uses-cert: stamp GOLD 3C90-47A3-D7B2-C708
void DabLinkStore::keep(const OtherEnsembles& ensembles) noexcept
{
    ensembles_ = ensembles;
}

// uses-cert: stamp GOLD A944-32A1-BC44-5E8E
void DabLinkStore::keep(const FrequencyEntries& frequencies) noexcept
{
    frequencies_ = frequencies;
}

// uses-cert: stamp GOLD B4F5-4663-1EB8-5793
FollowCandidates DabLinkStore::candidates(DabChannel current) const noexcept
{
    if (!service_) {
        return {};
    }
    return candidatesFrom({sets_, ensembles_, frequencies_},
                          {current, *service_});
}

}  // namespace radio
