// uses-cert: stamp-file GOLD 63BB-7613-0D1F-8EF0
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

/// The stage of that index.
// uses-cert: stamp GOLD 7CC0-15E5-0280-8892
core::EqStageIndex stageAt(std::size_t stage)
{
    return *core::EqStageIndex::make(static_cast<std::uint8_t>(stage));
}

/// The curve with the stages whose setting changed redrawn: a peak for a
/// setting, the flat band for none. The other stages keep their shape.
// uses-cert: stamp GOLD 2455-2C8F-85BF-FCDC
EqCurve redrawn(
    EqCurve curve, const SoundSettings& before, const SoundSettings& after)
{
    const EqCurve flat = factoryCurve(FactoryPreset::Neutral);
    for (std::size_t stage = 0; stage < after.eq.size(); ++stage) {
        if (after.eq[stage] == before.eq[stage]) {
            continue;
        }
        const auto& setting = after.eq[stage];
        curve = curve.withBand(stageAt(stage),
            setting ? peakOf(*setting) : flat.band(stageAt(stage)));
    }
    return curve;
}

/// What the profile shows of a band: none for the flat one, or for one
/// outside the limits of a profile band.
// uses-cert: stamp GOLD ED51-DF68-20B1-F184
EqStageSetting settingOf(const CurveBand& band, const CurveBand& flat)
{
    if (band == flat) {
        return std::nullopt;
    }
    const auto setting = EqBandSetting::make(
        band.frequency.value().value(),
        band.quality.value().value() / core::kQStepsPerUnit,
        band.gain.value().value() / kEqGainStepsPerDb);
    return setting ? EqStageSetting{*setting} : std::nullopt;
}

/// The settings a curve stands for.
// uses-cert: stamp GOLD CBF1-CBBE-086C-45EC
SoundSettings settingsOf(const EqCurve& curve)
{
    const EqCurve flat = factoryCurve(FactoryPreset::Neutral);
    SoundSettings sound;
    for (std::size_t stage = 0; stage < sound.eq.size(); ++stage) {
        sound.eq[stage] = settingOf(
            curve.band(stageAt(stage)), flat.band(stageAt(stage)));
    }
    return sound;
}

}  // namespace

// uses-cert: stamp GOLD CB7E-8ECB-4AB2-B1F9
FeatureApplier::FeatureApplier(mixer::EqBankSwitch& banks)
    : banks_(banks),
      curve_(factoryCurve(FactoryPreset::Neutral)),
      preset_(PresetId{FactoryPreset::Neutral})
{
}

// uses-cert: stamp GOLD 28F8-C68B-18D3-BC96
std::expected<void, DspError> FeatureApplier::change(
    const FeatureChange& change)
{
    SoundSettings next = desired_;
    std::visit([&next](const auto& group) { merge(next, group); }, change);
    if (next.eq == desired_.eq) {
        return {};
    }
    const EqCurve curve = redrawn(curve_, desired_, next);
    return load(curve).transform([this, &next, &curve] {
        desired_ = next;
        curve_ = curve;
        preset_.reset();
        stale_ = false;
    });
}

// uses-cert: stamp GOLD 69C1-8615-2952-CA7A
std::expected<void, DspError> FeatureApplier::shape(
    const EqCurve& curve, const std::optional<PresetId>& preset)
{
    if (curve == curve_) {
        preset_ = preset;
        return {};
    }
    return load(curve).transform([this, &curve, &preset] {
        seed(curve, preset);
        stale_ = false;
    });
}

// uses-cert: stamp GOLD 209E-DCA7-ACE9-AD30
void FeatureApplier::seed(
    const EqCurve& curve, const std::optional<PresetId>& preset)
{
    curve_ = curve;
    preset_ = preset;
    desired_ = settingsOf(curve);
    stale_ = true;
}

// uses-cert: stamp GOLD 1A2F-B788-73F6-3D6B
std::expected<void, DspError> FeatureApplier::reapply()
{
    if (!stale_) {
        return {};
    }
    return load(curve_).transform([this] { stale_ = false; });
}

// uses-cert: stamp GOLD E5EF-EE1A-CFFB-8046
void FeatureApplier::invalidate() noexcept
{
    banks_.reset();
    stale_ = curve_ != factoryCurve(FactoryPreset::Neutral);
}

/// One input is heard at a time. After a failure the sounding bank is brought
/// back at once, so that no later command pays for both; if even that fails,
/// the next reapply() does it.
// uses-cert: stamp GOLD 59FE-2CBB-FA56-FFEC
std::expected<void, DspError> FeatureApplier::load(const EqCurve& curve)
{
    const auto done = banks_.apply(curve, open_);
    if (!done && !banks_.settle()) {
        stale_ = true;
    }
    return done;
}

}  // namespace dsp
