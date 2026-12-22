// uses-cert: stamp-file GOLD E513-E1A4-3E4E-B5AD
/// @file
/// The DAB search.

#include "radio/dab_hunt.hpp"

#include "radio/dab_follow_policy.hpp"
#include "radio/fm_hunt.hpp"

namespace radio {

namespace {

/// The measure of the tuned ensemble, taken now.
// uses-cert: stamp GOLD 8FED-CFB5-4898-F9D0
std::optional<DabSignal> measureDab(FollowDesk& desk)
{
    DabTuner& dab = desk.hardware().tuners.dab();
    if (!dab.refresh()) {
        return std::nullopt;
    }
    return dab.signal();
}

}  // namespace

// uses-cert: stamp GOLD 5257-8372-9A7A-42B0
DabHunt::DabHunt(const Listening& origin, const FollowCandidates& list,
                 core::Ratio<core::percent> least) noexcept
    : origin_(origin), list_(list), least_(least)
{
}

// uses-cert: stamp GOLD 1B06-BE27-0377-5E52
RadioResult<HuntState> DabHunt::advance(FollowDesk& desk,
                                        IFmStationIdentity& station)
{
    RadioStatus done{};
    if (stage_ == DabProbeStage::Tune) {
        done = start(desk, station);
    } else if (stage_ == DabProbeStage::AwaitTune) {
        done = awaitTune(desk);
    } else if (stage_ == DabProbeStage::Verify) {
        done = verify(desk);
    } else {
        done = awaitList(desk);
    }
    return done.transform(
        [this] { return end_.value_or(HuntState::Searching); });
}

// uses-cert: stamp GOLD 97C9-2378-154D-67C2
RadioStatus DabHunt::start(FollowDesk& desk, IFmStationIdentity& station)
{
    if (next_ == list_.size()) {
        abort(desk);
        end_ = HuntState::Restored;
        return {};
    }
    const FollowCandidate& one = list_.at(next_);
    if (const auto* fm = std::get_if<FmCandidate>(&one)) {
        return tryFm(desk, station, *fm);
    }
    return tuneTo(desk, std::get<DabCandidate>(one));
}

// uses-cert: stamp GOLD 8D0E-C785-7B7E-CC5A
RadioStatus DabHunt::tuneTo(FollowDesk& desk, const DabCandidate& candidate)
{
    stage_ = DabProbeStage::AwaitTune;
    looks_ = 0;
    // A band switch boots the chip unmuted: mute after it.
    return desk.startDab(candidate.channel).and_then([&] {
        return desk.mute(AudioMute::Muted);
    });
}

// uses-cert: stamp GOLD 8F7E-41BB-378B-2437
RadioStatus DabHunt::tryFm(FollowDesk& desk, IFmStationIdentity& station,
                           const FmCandidate& candidate)
{
    const auto probe = desk.mute(AudioMute::Muted).and_then([&] {
        return probeStation(desk, station, candidate.frequency);
    });
    if (!probe) {
        return std::unexpected(probe.error());
    }
    if (probe->pi != candidate.pi) {
        drop();
        return {};
    }
    end_ = HuntState::Switched;
    return desk.mute(AudioMute::Unmuted);
}

// uses-cert: stamp GOLD 8FE0-C4B2-F18D-FDB6
RadioStatus DabHunt::awaitTune(FollowDesk& desk)
{
    const auto progress = desk.pollDab();
    if (!progress) {
        return std::unexpected(progress.error());
    }
    if (*progress == TuneProgress::Pending) {
        if (++looks_ == kDabTuneLooks) {
            drop();
        }
        return {};
    }
    const auto signal = desk.hardware().tuners.dab().signal();
    if (!signal || !isReceived(*signal, least_)) {
        drop();
        return {};
    }
    stage_ = DabProbeStage::AwaitList;
    looks_ = 0;
    return {};
}

// uses-cert: stamp GOLD 9161-13C2-4A5B-0BB4
RadioStatus DabHunt::awaitList(FollowDesk& desk)
{
    if (!desk.loadServices()) {
        if (++looks_ == kDabListLooks) {
            drop();
        }
        return {};
    }
    const auto& wanted = std::get<DabCandidate>(list_.at(next_));
    if (!desk.play(wanted.service)) {
        drop();
        return {};
    }
    stage_ = DabProbeStage::Verify;
    return {};
}

// uses-cert: stamp GOLD C869-01EB-8A95-8C20
RadioStatus DabHunt::verify(FollowDesk& desk)
{
    const auto signal = measureDab(desk);
    if (!signal || !isReceived(*signal, least_)) {
        drop();
        return {};
    }
    end_ = HuntState::Switched;
    return desk.mute(AudioMute::Unmuted);
}

// uses-cert: stamp GOLD 5015-8797-8B96-2E3E
void DabHunt::drop() noexcept
{
    ++next_;
    stage_ = DabProbeStage::Tune;
}

// uses-cert: stamp GOLD 6237-3A66-DC8A-9152
void DabHunt::abort(FollowDesk& desk)
{
    // The chip may be out of reach: the service then forgets it.
    static_cast<void>(desk.restore(origin_));
    static_cast<void>(desk.mute(AudioMute::Unmuted));
}

// uses-cert: stamp GOLD D0A7-1124-2D4C-A2EA
const Listening& DabHunt::origin() const noexcept
{
    return origin_;
}

// uses-cert: stamp GOLD 1BCF-632A-82DA-CDE1
std::optional<FollowCandidate> DabHunt::taken() const noexcept
{
    if (end_ != HuntState::Switched) {
        return std::nullopt;
    }
    return list_.at(next_);
}

}  // namespace radio
