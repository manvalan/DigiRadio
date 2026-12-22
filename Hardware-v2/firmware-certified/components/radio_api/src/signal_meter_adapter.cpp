// uses-cert: stamp-file GOLD DEAB-A5A3-0273-D11B
#include "radio_api/signal_meter_adapter.hpp"

#include <algorithm>

#include "radio_api/signal_score_constants.hpp"

namespace radio_api {

namespace {

/// Where a value falls in its range, from nothing to the full score.
// uses-cert: stamp GOLD D530-4D4D-AAC5-6041
int scaled(int value, ScoreRange range) noexcept
{
    const int share =
        (value - range.low) * kFullScore / (range.high - range.low);
    return std::clamp(share, 0, kFullScore);
}

/// Two scores weighed by the share of the first.
// uses-cert: stamp GOLD 2C62-4AB0-C6CC-84FA
int blended(int first, int second, int firstShare) noexcept
{
    return (first * firstShare + second * (kFullScore - firstShare)) /
           kFullScore;
}

// uses-cert: stamp GOLD 4718-94EA-DB93-BF8F
api::SignalGrade gradeOf(int score) noexcept
{
    for (const GradeFloor& floor : kGradeFloors) {
        if (score >= floor.score) {
            return floor.grade;
        }
    }
    return api::SignalGrade::None;
}

// uses-cert: stamp GOLD 717C-9C14-1EA7-CC29
api::SignalQualityView scoredView(api::SignalQualityView view,
                                  int score) noexcept
{
    view.quality = core::Ratio<core::percent>{score};
    view.grade = gradeOf(score);
    return view;
}

// uses-cert: stamp GOLD F6C1-4ED9-387A-475C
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
        .level = core::Level<core::dBuV>{signal.rssi.dbuv},
        .snr = signal.snr};
    return scoredView(view, locked ? blend : std::min(blend, kUnlockedFmCap));
}

// uses-cert: stamp GOLD D2BA-88F9-E676-C57B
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

// uses-cert: stamp GOLD D56F-8C7C-4985-C12C
api::SignalQualityView dabView(const radio::DabSignal& signal) noexcept
{
    const bool locked =
        signal.lock.acquisition == radio::Acquisition::Acquired;
    const api::SignalQualityView view{
        .band = api::TunerBand::Dab,
        .lock = locked ? api::SignalLock::Locked : api::SignalLock::Unlocked,
        .level = core::Level<core::dBuV>{signal.levels.rssi.dbuv},
        .snr = signal.levels.cnr,
        .dab = {.ficQuality = signal.fic.quality,
                .fibErrors = signal.fic.errorCount,
                .fic = signal.fic.errors ? api::FicState::Unreadable
                                         : api::FicState::Readable}};
    return scoredView(view, dabScore(signal));
}

}  // namespace

// uses-cert: stamp GOLD 77C6-05AA-7056-2FF0
SignalMeterAdapter::SignalMeterAdapter(
    const radio::IRadioHealthSource& health,
    const radio::IAnalogState& analog) noexcept
    : health_(health), analog_(analog)
{
}

std::expected<api::SignalQualityView, api::PortFailure>
// uses-cert: stamp GOLD 93D3-0188-2EFE-F461
SignalMeterAdapter::quality() const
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
