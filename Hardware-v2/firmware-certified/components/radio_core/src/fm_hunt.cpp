// uses-cert: stamp-file GOLD 30DD-CCA3-B2A6-BC99
/// @file
/// The FM search.

#include "radio/fm_hunt.hpp"

namespace radio {

namespace {

/// Waits for the PI of the tuned station, at most the PI wait.
// uses-cert: stamp GOLD 9EC5-893E-11FD-462B
std::optional<RdsProgramId> hearPi(FollowDesk& desk,
                                   IFmStationIdentity& station)
{
    station.forget();
    for (core::Delay<core::ms> waited{0}; waited < kFmFollowLimits.piWait;
         waited = waited + kAfPiPoll) {
        desk.wait(kAfPiPoll);
        if (station.read(desk.hardware()) && station.station()) {
            return station.station()->pi;
        }
    }
    return std::nullopt;
}

/// The stronger of the two.
// uses-cert: stamp GOLD 9CEE-235A-1F36-0C70
std::optional<FmProbe> stronger(const std::optional<FmProbe>& best,
                                const std::optional<FmProbe>& next) noexcept
{
    if (!next || (best && best->rssi.dbuv >= next->rssi.dbuv)) {
        return best;
    }
    return next;
}

/// Whether the chosen frequency still carries the programme.
// uses-cert: stamp GOLD 13AE-21B2-A2BF-6B2F
bool carriesUs(FollowDesk& desk, IFmStationIdentity& station,
               const FmProbe& chosen, const FmProbe& home)
{
    const auto there = probeStation(desk, station, chosen.frequency);
    return there && there->pi == home.pi;
}

/// Tunes home again.
// uses-cert: stamp GOLD B851-FF4B-71F9-3AC1
RadioStatus goHome(FollowDesk& desk, const FmFrequency& home)
{
    return desk.probe(home).transform([](const FmSignal&) {});
}

}  // namespace

// uses-cert: stamp GOLD C0CB-4F8E-0AF5-14F7
RadioResult<FmProbe> probeStation(FollowDesk& desk, IFmStationIdentity& station,
                             const FmFrequency& frequency)
{
    const auto signal = desk.probe(frequency);
    if (!signal) {
        return std::unexpected(signal.error());
    }
    FmProbe probe{frequency, signal->rssi, signal->validity};
    if (probe.validity == SignalValidity::Valid) {
        probe.pi = hearPi(desk, station);
    }
    return probe;
}

// uses-cert: stamp GOLD 5C47-2C6C-1144-A060
FmCandidateList candidatesOf(const AfList& alternates,
                             const FmFrequency& home) noexcept
{
    FmCandidateList found;
    for (std::size_t at = 0; at < alternates.size(); ++at) {
        const auto one = FmFrequency::make(alternates.at(at));
        if (one && *one != home) {
            static_cast<void>(found.append(*one));
        }
    }
    return found;
}

// uses-cert: stamp GOLD D91B-A0F0-103C-DDE9
FmHunt::FmHunt(const FmProbe& origin,
               const FmCandidateList& candidates) noexcept
    : origin_(origin), candidates_(candidates)
{
}

// uses-cert: stamp GOLD 3268-D7E7-0364-3B60
RadioResult<HuntState> FmHunt::advance(FollowDesk& desk,
                                       IFmStationIdentity& station)
{
    const RadioStatus muted = desk.mute(AudioMute::Muted);
    if (!muted) {
        return std::unexpected(muted.error());
    }
    if (next_ == candidates_.size()) {
        return settle(desk, station)
            .and_then([&] { return desk.mute(AudioMute::Unmuted); })
            .transform([this] {
                return hop_ ? HuntState::Switched : HuntState::Restored;
            });
    }
    return tryOne(desk, station)
        .and_then([&] { return desk.mute(AudioMute::Unmuted); })
        .transform([] { return HuntState::Searching; });
}

// uses-cert: stamp GOLD EBF2-D401-9A8F-3175
RadioStatus FmHunt::tryOne(FollowDesk& desk, IFmStationIdentity& station)
{
    const auto probe = probeStation(desk, station, candidates_.at(next_++));
    if (!probe) {
        return std::unexpected(probe.error());
    }
    best_ = stronger(best_, chooseAf(origin_, *probe, kFmFollowLimits));
    return goHome(desk, origin_.frequency);
}

// uses-cert: stamp GOLD 715F-C381-9505-AC9E
RadioStatus FmHunt::settle(FollowDesk& desk, IFmStationIdentity& station)
{
    if (!best_) {
        return {};
    }
    if (carriesUs(desk, station, *best_, origin_)) {
        hop_ = FmHop{origin_.frequency, best_->frequency};
        return {};
    }
    return goHome(desk, origin_.frequency);
}

// uses-cert: stamp GOLD 22A3-9CED-1217-73B8
void FmHunt::abort(FollowDesk& desk)
{
    // The chip may be out of reach: the service then forgets it.
    static_cast<void>(goHome(desk, origin_.frequency));
    static_cast<void>(desk.mute(AudioMute::Unmuted));
}

// uses-cert: stamp GOLD B1C1-4F3F-6BFD-EFBE
std::optional<FmHop> FmHunt::hop() const noexcept
{
    return hop_;
}

}  // namespace radio
