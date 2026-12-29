// uses-cert: stamp-file GOLD D06E-4F81-BD37-428F
#include "radio_api/signal_meter_adapter.hpp"

#include <algorithm>

#include "radio_api/signal_score_constants.hpp"

namespace radio_api {

namespace {

/// Where a value falls in its range, from nothing to the full score.
// uses-cert: stamp GOLD B13D-FDE2-0257-1B0F
int scaled(int value, ScoreRange range) noexcept
{
    const int share =
        (value - range.low) * kFullScore / (range.high - range.low);
    return std::clamp(share, 0, kFullScore);
}

/// Two scores weighed by the share of the first.
// uses-cert: stamp GOLD CC2C-ACF3-8F6C-9642
int blended(int first, int second, int firstShare) noexcept
{
    return (first * firstShare + second * (kFullScore - firstShare)) /
           kFullScore;
}

// uses-cert: stamp GOLD 47C1-70A3-4E5A-1945
api::SignalGrade gradeOf(int score) noexcept
{
    for (const GradeFloor& floor : kGradeFloors) {
        if (score >= floor.score) {
            return floor.grade;
        }
    }
    return api::SignalGrade::None;
}

// uses-cert: stamp GOLD 4C65-2539-F8EC-4E5F
api::SignalQualityView scoredView(api::SignalQualityView view,
                                  int score) noexcept
{
    view.score = {core::Ratio<core::percent>{score}, gradeOf(score)};
    return view;
}

// uses-cert: stamp GOLD D9C9-59CA-5113-BEE9
api::SignalQualityView fmView(const radio::FmSignal& signal) noexcept
{
    const bool locked = signal.validity == radio::SignalValidity::Valid;
    const int snr = static_cast<int>(signal.snr.value());
    const int blend =
        blended(scaled(snr, kFmSnrRange),
                scaled(signal.rssi.dbuv, kFmLevelRange), kFmSnrShare);
    const api::SignalQualityView view{
        .band = api::TunerBand::Fm,
        .lock = locked ? api::SignalLock::Locked : api::SignalLock::Unlocked,
        .strength = {.level = core::Level<core::dBuV>{signal.rssi.dbuv},
                     .snr = signal.snr}};
    return scoredView(view, locked ? blend : std::min(blend, kUnlockedFmCap));
}

// uses-cert: stamp GOLD 9B6C-B29A-7939-5823
int dabScore(const radio::DabSignal& signal) noexcept
{
    if (signal.lock.acquisition != radio::Acquisition::Acquired) {
        return 0;
    }
    const int fic = std::clamp(
        static_cast<int>(signal.fic.quality.value()), 0, kFullScore);
    const int cnr = static_cast<int>(signal.levels.cnr.value());
    return blended(fic, scaled(cnr, kDabCnrRange), kDabFicShare);
}

// uses-cert: stamp GOLD 990A-3CC8-8AB3-F500
api::SignalQualityView dabView(const radio::DabSignal& signal) noexcept
{
    const bool locked =
        signal.lock.acquisition == radio::Acquisition::Acquired;
    const api::SignalQualityView view{
        .band = api::TunerBand::Dab,
        .lock = locked ? api::SignalLock::Locked : api::SignalLock::Unlocked,
        .strength = {.level =
                         core::Level<core::dBuV>{signal.levels.rssi.dbuv},
                     .snr = signal.levels.cnr},
        .dab = {.ficQuality = signal.fic.quality,
                .fibErrors = signal.fic.errorCount,
                .fic = signal.fic.errors ? api::FicState::Unreadable
                                         : api::FicState::Readable}};
    return scoredView(view, dabScore(signal));
}

/// The last tune as the HTTP layer sees it: the automatic capacitor has
/// no step.
// uses-cert: stamp GOLD 0E43-0B02-2BB9-0F55
api::LastTune lastTuneOf(const radio::TuneAge& tune) noexcept
{
    const std::uint16_t step = tune.capacitor.chipValue();
    const bool automatic =
        step == radio::AntennaCapacitor::automatic().chipValue();
    return {.antcap = automatic ? std::nullopt
                                : std::optional<std::uint16_t>{step},
            .since = tune.since};
}

}  // namespace

// uses-cert: stamp GOLD 1E5F-5FA5-CC08-6F4A
SignalMeterAdapter::SignalMeterAdapter(
    const radio::IRadioHealthSource& health,
    const radio::IAnalogState& analog,
    const radio::ITuneSource& tunes) noexcept
    : health_(health), analog_(analog), tunes_(tunes)
{
}

std::expected<api::SignalQualityView, api::PortFailure>
// uses-cert: stamp GOLD 257C-8584-A5A8-8977
SignalMeterAdapter::quality() const
{
    return measured().transform([&](api::SignalQualityView view) {
        if (const auto tune = tunes_.lastTune()) {
            view.tune = lastTuneOf(*tune);
        }
        return view;
    });
}

std::expected<api::SignalQualityView, api::PortFailure>
// uses-cert: stamp GOLD CFCC-B967-1141-70B9
SignalMeterAdapter::measured() const
{
    if (!analog_.analogOn()) {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
    const radio::RadioHealth health = health_.health();
    if (health.chip.run != radio::ChipRun::Booted) {
        return std::unexpected(api::PortFailure::NotBooted);
    }
    if (health.chip.band == radio::Band::Fm && health.fm) {
        return fmView(*health.fm);
    }
    if (health.chip.band == radio::Band::Dab && health.dab) {
        return dabView(*health.dab);
    }
    return std::unexpected(api::PortFailure::Unavailable);
}

}  // namespace radio_api
