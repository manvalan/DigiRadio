// uses-cert: stamp-file GOLD F9AA-D494-6E8B-859F
/// @file
/// DAB following.

#include "radio/dab_following.hpp"

#include <variant>

namespace radio {

namespace {

/// The single place of a return.
// uses-cert: stamp GOLD 99C2-0732-71AD-9E27
FollowCandidates returnTo(const DabReturnTarget& target) noexcept
{
    FollowCandidates one;
    static_cast<void>(
        one.append(DabCandidate{target.channel, target.service}));
    return one;
}

/// What to count for a taken candidate, and the way back from FM.
// uses-cert: stamp GOLD 1B87-9F11-9D4F-723E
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
// uses-cert: stamp GOLD 942D-8587-D224-25FC
bool movedAway(const DabReturnPolicy& way, const IFmStationIdentity& station)
{
    const auto kept = way.target();
    const auto heard = station.station();
    return kept && heard && heard->pi != kept->viaPi;
}

/// Arms the way back after a fall to FM, forgets it on a DAB service.
// uses-cert: stamp GOLD 2883-21F0-9674-CE51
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

// uses-cert: stamp GOLD 0084-3CAB-CEAC-0A59
DabFollowing::DabFollowing(IFmStationIdentity& station,
                           IFollowLog& log) noexcept
    : station_(station), log_(log)
{
}

// uses-cert: stamp GOLD FCAD-EF34-F12B-E6F6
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

// uses-cert: stamp GOLD A5D8-998C-8DB6-319D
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

// uses-cert: stamp GOLD E020-A62B-FD2D-12A9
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

// uses-cert: stamp GOLD 4857-DED4-5BF5-095E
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

// uses-cert: stamp GOLD 1BEE-9073-0406-A854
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

// uses-cert: stamp GOLD 0570-9242-9216-F3B3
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

// uses-cert: stamp GOLD D682-93BD-3B87-0019
void DabFollowing::finish(core::Instant<core::ms> now)
{
    if (const auto taken = hunt_->taken()) {
        keepWayBack(back_, hunt_->origin(), *taken, now);
        log_.note(eventOf(hunt_->origin(), *taken));
    }
    policy_.hunted(now);
    hunt_.reset();
}

// uses-cert: stamp GOLD 045A-249F-10AF-B0FB
void DabFollowing::interrupt(FollowDesk& desk)
{
    endHunt(hunt_, desk);
}

// uses-cert: stamp GOLD A637-09CE-D531-B456
void DabFollowing::cancel() noexcept
{
    hunt_.reset();
}

// uses-cert: stamp GOLD 57C1-C574-2D5B-8FDD
void DabFollowing::release()
{
    if (back_.target()) {
        back_.cancel();
        log_.note(follow::FallbackEnded{});
    }
}

// uses-cert: stamp GOLD 56DB-F538-EE0B-1F27
bool DabFollowing::isHunting() const noexcept
{
    return hunt_.has_value();
}

}  // namespace radio
