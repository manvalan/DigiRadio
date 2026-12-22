// uses-cert: stamp-file GOLD 8290-DEBC-71FF-FE35
/// @file
/// DAB following.

#include "radio/dab_following.hpp"

#include <variant>

namespace radio {

namespace {

/// The single place of a return.
// uses-cert: stamp GOLD 5117-39CB-0F0C-10E3
FollowCandidates returnTo(const DabReturnTarget& target) noexcept
{
    FollowCandidates one;
    static_cast<void>(
        one.append(DabCandidate{target.channel, target.service}));
    return one;
}

/// What to count for a taken candidate, and the way back from FM.
// uses-cert: stamp GOLD 56C5-7B0D-4E8D-B6B1
FollowEvent eventOf(const Listening& origin,
                    const FollowCandidate& taken) noexcept
{
    if (std::holds_alternative<FmCandidate>(taken)) {
        return follow::FellBack{};
    }
    if (origin.band == Band::Fm) {
        return follow::Returned{};
    }
    return follow::DabSwitched{};
}

/// Whether the station heard is no longer the one that took the place.
// uses-cert: stamp GOLD B8E2-7992-C650-C1B5
bool movedAway(const DabReturnPolicy& way, const IFmStationIdentity& station)
{
    const auto kept = way.target();
    const auto heard = station.station();
    return kept && heard && heard->pi != kept->viaPi;
}

/// Arms the way back after a fall to FM, forgets it on a DAB service.
// uses-cert: stamp GOLD D9D5-C38D-9655-74E5
void keepWayBack(DabReturnPolicy& way, const Listening& origin,
                 const FollowCandidate& taken, core::Instant<core::ms> now)
{
    const auto* fm = std::get_if<FmCandidate>(&taken);
    if (fm == nullptr) {
        way.cancel();
        return;
    }
    way.arm({*origin.dab, origin.service->serviceId, fm->pi}, now);
}

}  // namespace

// uses-cert: stamp GOLD F01E-8365-769D-7321
DabFollowing::DabFollowing(IFmStationIdentity& station,
                           IFollowLog& log) noexcept
    : station_(station), log_(log)
{
}

// uses-cert: stamp GOLD C7CB-7FF8-72DE-D819
RadioStatus DabFollowing::step(const DabTurn& turn)
{
    if (hunt_) {
        return search(turn.desk, turn.now);
    }
    const auto band = turn.desk.listening().band;
    if (band == Band::Dab) {
        return watch(turn.desk, turn.now);
    }
    if (band == Band::Fm) {
        tryReturn(turn);
    }
    return {};
}

// uses-cert: stamp GOLD B962-CEAF-941E-F0C6
RadioStatus DabFollowing::watch(FollowDesk& desk, core::Instant<core::ms> now)
{
    const Listening playing = desk.listening();
    // A DAB programme chosen again leaves nothing to return to.
    release();
    policy_.track(playing.service.transform(
                      [](const DabServiceRef& ref) { return ref.serviceId; }),
                  now);
    if (!playing.service || !playing.dab) {
        return {};
    }
    DabTuner& dab = desk.hardware().tuners.dab();
    const RadioStatus measured = dab.refresh();
    if (!measured) {
        return measured;
    }
    policy_.observe(*dab.signal());
    if (policy_.need(now) == HuntNeed::Hunt) {
        begin(playing, now);
        return {};
    }
    return isReceived(*dab.signal(), kDabWeakFic) ? readLinks(desk, now)
                                                  : RadioStatus{};
}

// uses-cert: stamp GOLD 7176-7679-0EB1-043B
RadioStatus DabFollowing::readLinks(FollowDesk& desk,
                                    core::Instant<core::ms> now)
{
    RadioHardware& radio = desk.hardware();
    DabEventLog& events = radio.tuners.dab().events();
    if (!policy_.wantsLinks(now) && !events.pending().hasLinkingNews()) {
        return {};
    }
    events.clear();
    policy_.linksRead(now);
    return reader_.read(radio.dabLink, desk.listening().service->serviceId,
                        links_);
}

// uses-cert: stamp GOLD C591-F92D-FCAD-EFC7
void DabFollowing::begin(const Listening& playing,
                         core::Instant<core::ms> now)
{
    const auto places = links_.candidates(*playing.dab);
    if (places.size() == 0) {
        policy_.hunted(now);
        return;
    }
    hunt_.emplace(playing, places, kDabWeakFic);
    log_.note(follow::DabHunted{});
}

// uses-cert: stamp GOLD EE62-6079-BD5F-A01B
void DabFollowing::tryReturn(const DabTurn& turn)
{
    if (movedAway(back_, station_)) {
        release();
        return;
    }
    if (const auto target = back_.due(turn.now, turn.back)) {
        back_.tried(turn.now);
        hunt_.emplace(turn.desk.listening(), returnTo(*target),
                      kDabReturnFic);
        log_.note(follow::DabHunted{});
    }
}

// uses-cert: stamp GOLD DCC0-8D6D-1035-BAB8
RadioStatus DabFollowing::search(FollowDesk& desk,
                                 core::Instant<core::ms> now)
{
    const auto state = hunt_->advance(desk, station_);
    if (!state) {
        interrupt(desk);
        policy_.hunted(now);
        return std::unexpected(state.error());
    }
    if (*state != HuntState::Searching) {
        finish(now);
    }
    return {};
}

// uses-cert: stamp GOLD 0D29-916A-67BC-AA1A
void DabFollowing::finish(core::Instant<core::ms> now)
{
    if (const auto taken = hunt_->taken()) {
        keepWayBack(back_, hunt_->origin(), *taken, now);
        log_.note(eventOf(hunt_->origin(), *taken));
    }
    policy_.hunted(now);
    hunt_.reset();
}

// uses-cert: stamp GOLD D975-90A1-1BE0-24F8
void DabFollowing::interrupt(FollowDesk& desk)
{
    endHunt(hunt_, desk);
}

// uses-cert: stamp GOLD 5529-D304-F37C-1EB5
void DabFollowing::cancel() noexcept
{
    hunt_.reset();
}

// uses-cert: stamp GOLD 31E7-2E86-9148-B2EC
void DabFollowing::release()
{
    if (back_.target()) {
        back_.cancel();
        log_.note(follow::FallbackEnded{});
    }
}

// uses-cert: stamp GOLD 4BFD-87DF-5C3A-8D9C
bool DabFollowing::isHunting() const noexcept
{
    return hunt_.has_value();
}

}  // namespace radio
