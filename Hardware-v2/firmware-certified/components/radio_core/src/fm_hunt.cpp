// uses-cert: stamp-file GOLD DC08-46D3-5CB0-7D92
/// @file
/// The FM search.

#include "radio/fm_hunt.hpp"

namespace radio {

namespace {

/// Waits for the PI of the tuned station, at most the PI wait.
// uses-cert: stamp GOLD A4AE-BE1D-8CED-B89E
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

/// Tunes and measures; the PI is heard only on a usable signal.
// uses-cert: stamp GOLD E5CC-ED2C-11B3-7CFA
RadioResult<FmProbe> probeAt(FollowDesk& desk, IFmStationIdentity& station,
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

/// The stronger of the two.
// uses-cert: stamp GOLD D862-71D5-482B-FFB2
std::optional<FmProbe> stronger(const std::optional<FmProbe>& best,
                                const std::optional<FmProbe>& next) noexcept
{
    if (!next || (best && best->rssi.dbuv >= next->rssi.dbuv)) {
        return best;
    }
    return next;
}

/// Whether the chosen frequency still carries the programme.
// uses-cert: stamp GOLD 7FD3-3D08-562F-141E
bool carriesUs(FollowDesk& desk, IFmStationIdentity& station,
               const FmProbe& chosen, const FmProbe& home)
{
    const auto there = probeAt(desk, station, chosen.frequency);
    return there && there->pi == home.pi;
}

/// Tunes home again.
// uses-cert: stamp GOLD B561-81FD-6310-358E
RadioStatus goHome(FollowDesk& desk, const FmFrequency& home)
{
    return desk.probe(home).transform([](const FmSignal&) {});
}

}  // namespace

// uses-cert: stamp GOLD 91B5-E79E-1EFF-376A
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

// uses-cert: stamp GOLD 6719-2F17-5C6F-B5F7
FmHunt::FmHunt(const FmProbe& origin,
               const FmCandidateList& candidates) noexcept
    : origin_(origin), candidates_(candidates)
{
}

// uses-cert: stamp GOLD D19E-CF31-8E4F-4E48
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

// uses-cert: stamp GOLD A1EA-373E-986C-C498
RadioStatus FmHunt::tryOne(FollowDesk& desk, IFmStationIdentity& station)
{
    const auto probe = probeAt(desk, station, candidates_.at(next_++));
    if (!probe) {
        return std::unexpected(probe.error());
    }
    best_ = stronger(best_, chooseAf(origin_, *probe, kFmFollowLimits));
    return goHome(desk, origin_.frequency);
}

// uses-cert: stamp GOLD 6AFC-E8C4-A627-5B28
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

// uses-cert: stamp GOLD 5394-FAD8-065F-46C1
void FmHunt::abort(FollowDesk& desk)
{
    // The chip may be out of reach: the service then forgets it.
    static_cast<void>(goHome(desk, origin_.frequency));
    static_cast<void>(desk.mute(AudioMute::Unmuted));
}

// uses-cert: stamp GOLD 29F5-9E18-D0E7-2779
std::optional<FmHop> FmHunt::hop() const noexcept
{
    return hop_;
}

}  // namespace radio
