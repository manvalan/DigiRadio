// uses-cert: stamp-file GOLD B2EF-D190-6439-2387
/// @file
/// Keeps the wanted sound and writes it on the running program.

#include "dsp/feature_applier.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <variant>

#include "core/eq_stage.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp/eq_curve.hpp"
#include "dsp/factory_presets.hpp"

namespace dsp {

static_assert(kEqFirstFreeStage + kEqFreeStages == core::kEqStageCount,
              "the free bands reach the end of the EQ block");

namespace {

/// Puts the bands of the profile in their stages.
// uses-cert: stamp GOLD DF20-602D-E69A-66AD
void merge(SoundSettings& sound, const ProfileBands& bands)
{
    std::ranges::copy(bands.stages,
                      sound.eq.begin() + kEqFirstProfileStage);
}

/// Puts the free bands in their stages.
// uses-cert: stamp GOLD 0303-416F-2ACB-D83D
void merge(SoundSettings& sound, const FreeBands& bands)
{
    std::ranges::copy(bands.stages, sound.eq.begin() + kEqFirstFreeStage);
}

/// Puts both groups of bands in their stages.
// uses-cert: stamp GOLD DF84-AC67-087B-6A1F
void merge(SoundSettings& sound, const EqBands& bands)
{
    merge(sound, bands.profile);
    merge(sound, bands.free);
}

/// The band of a curve for a wanted setting, to the steps of the curve: whole
/// hertz, hundredths of q, tenths of dB. A setting is inside every range.
// uses-cert: stamp GOLD 428C-75EB-ADA1-1AFF
CurveBand peakOf(const EqBandSetting& setting)
{
    const core::Frequency<core::Hz> centre{
        static_cast<core::Frequency<core::Hz>::Rep>(
            std::lround(setting.centerHz()))};
    const core::Level<core::ddB> gain{static_cast<std::int32_t>(
        std::lround(setting.gainDb() * kEqGainStepsPerDb))};
    return {CurveBandType::Peak, *core::EqFrequency::make(centre),
            *core::QFactor::make(setting.q()), *core::EqGain::make(gain)};
}

/// The flat curve with the wanted bands in their stages.
// uses-cert: stamp GOLD A8A8-99D3-0524-4D0B
EqCurve curveOf(const SoundSettings& sound)
{
    EqCurve curve = factoryCurve(FactoryPreset::Neutral);
    for (std::size_t stage = 0; stage < sound.eq.size(); ++stage) {
        if (const auto& setting = sound.eq[stage]) {
            curve = curve.withBand(
                *core::EqStageIndex::make(static_cast<std::uint8_t>(stage)),
                peakOf(*setting));
        }
    }
    return curve;
}

}  // namespace

// uses-cert: stamp GOLD 0A31-BBFA-164D-EFE2
std::expected<void, DspError> FeatureApplier::change(
    const FeatureChange& change)
{
    SoundSettings next = desired_;
    std::visit([&next](const auto& group) { merge(next, group); }, change);
    if (next.eq == desired_.eq) {
        return {};
    }
    return load(next).transform([this, &next] {
        desired_ = next;
        stale_ = false;
    });
}

// uses-cert: stamp GOLD A5A5-8A47-E260-A2E8
std::expected<void, DspError> FeatureApplier::reapply()
{
    if (!stale_) {
        return {};
    }
    return load(desired_).transform([this] { stale_ = false; });
}

// uses-cert: stamp GOLD DE84-0786-D858-394A
void FeatureApplier::invalidate() noexcept
{
    banks_.reset();
    stale_ = std::ranges::any_of(desired_.eq,
        [](const EqStageSetting& setting) { return setting.has_value(); });
}

/// One input is heard at a time. After a failure the sounding bank is brought
/// back at once, so that no later command pays for both; if even that fails,
/// the next reapply() does it.
// uses-cert: stamp GOLD 20EB-736E-F243-7353
std::expected<void, DspError> FeatureApplier::load(const SoundSettings& sound)
{
    const auto done = banks_.apply(
        curveOf(sound), mixer::OpenInputCount::fixed(1));
    if (!done && !banks_.settle()) {
        stale_ = true;
    }
    return done;
}

}  // namespace dsp
