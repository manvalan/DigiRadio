// uses-cert: stamp-file GOLD 4347-36E9-3FCC-6CDE
/// @file
/// The DAB search.

#include "radio/dab_hunt.hpp"

#include "radio/dab_follow_policy.hpp"
#include "radio/fm_hunt.hpp"

namespace radio {

namespace {

/// The measure of the tuned ensemble, taken now.
// uses-cert: stamp GOLD 7612-5430-36EC-9025
std::optional<DabSignal> measureDab(FollowDesk& desk)
{
    DabTuner& dab = desk.hardware().tuners.dab();
    if (!dab.refresh()) {
        return std::nullopt;
    }
    return dab.signal();
}

}  // namespace

// uses-cert: stamp GOLD BB30-913D-87A9-2ABB
DabHunt::DabHunt(const Listening& origin, const FollowCandidates& list,
                 core::Ratio<core::percent> least) noexcept
    : origin_(origin), list_(list), least_(least)
{
}

// uses-cert: stamp GOLD 60F2-4711-9A8F-413E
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

// uses-cert: stamp GOLD BEA5-186B-E62C-3BA4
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

// uses-cert: stamp GOLD 01AB-3514-79E0-4604
RadioStatus DabHunt::tuneTo(FollowDesk& desk, const DabCandidate& candidate)
{
    stage_ = DabProbeStage::AwaitTune;
    looks_ = 0;
    // A band switch boots the chip unmuted: mute after it.
    return desk.startDab(candidate.channel).and_then([&] {
        return desk.mute(AudioMute::Muted);
    });
}

// uses-cert: stamp GOLD 28E3-72A8-1002-F1D4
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

// uses-cert: stamp GOLD 6DB0-3BF4-1417-28E8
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

// uses-cert: stamp GOLD 2E2A-0946-4D87-8F6F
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

// uses-cert: stamp GOLD 3B61-5818-7F2E-5EDF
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

// uses-cert: stamp GOLD 60C4-FE93-4731-9BBB
void DabHunt::drop() noexcept
{
    ++next_;
    stage_ = DabProbeStage::Tune;
}

// uses-cert: stamp GOLD 6A9F-5442-65F6-18D4
void DabHunt::abort(FollowDesk& desk)
{
    // The chip may be out of reach: the service then forgets it.
    static_cast<void>(desk.restore(origin_));
    static_cast<void>(desk.mute(AudioMute::Unmuted));
}

// uses-cert: stamp GOLD 947B-B473-F51E-EBB7
const Listening& DabHunt::origin() const noexcept
{
    return origin_;
}

// uses-cert: stamp GOLD 46A9-32EC-53C8-B66B
std::optional<FollowCandidate> DabHunt::taken() const noexcept
{
    if (end_ != HuntState::Switched) {
        return std::nullopt;
    }
    return list_.at(next_);
}

}  // namespace radio
