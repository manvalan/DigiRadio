// uses-cert: stamp-file GOLD 314D-0146-A3B6-B3CB
/// @file
/// Keeps the wanted sound and writes it on the running program.

#include "dsp/feature_applier.hpp"

#include <algorithm>
#include <variant>

#include "dsp/eq_constants.hpp"

namespace dsp {

static_assert(kEqFirstFreeStage + kEqFreeStages == kEqStageCount,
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

}  // namespace

// uses-cert: stamp GOLD C37A-AB53-8362-5072
std::expected<void, DspError> FeatureApplier::change(
    const FeatureChange& change)
{
    SoundSettings next = desired_;
    std::visit([&next](const auto& group) { merge(next, group); }, change);
    return adopt(next);
}

// uses-cert: stamp GOLD E5B8-42B0-C064-435F
std::expected<void, DspError> FeatureApplier::reapply()
{
    for (std::size_t stage = 0; stage < stale_.size(); ++stage) {
        if (!stale_.test(stage)) {
            continue;
        }
        const auto done = write(stage, desired_.eq[stage]);
        if (!done) {
            return done;
        }
        stale_.reset(stage);
    }
    return {};
}

// uses-cert: stamp GOLD 1870-7A27-E321-5FB8
void FeatureApplier::invalidate() noexcept
{
    for (std::size_t stage = 0; stage < stale_.size(); ++stage) {
        if (desired_.eq[stage]) {
            stale_.set(stage);
        }
    }
}

/// Writes what differs; a failure puts the stages touched back.
// uses-cert: stamp GOLD 6D71-16F3-9879-08A4
std::expected<void, DspError> FeatureApplier::adopt(const SoundSettings& next)
{
    std::bitset<kEqStageCount> touched;
    for (std::size_t stage = 0; stage < touched.size(); ++stage) {
        if (next.eq[stage] == desired_.eq[stage]) {
            continue;
        }
        touched.set(stage);
        const auto done = write(stage, next.eq[stage]);
        if (!done) {
            stale_ |= touched;
            // The cause reported is the first one; what stays marked is
            // tried again by the next reapply().
            static_cast<void>(reapply());
            return done;
        }
    }
    stale_ &= ~touched;
    desired_ = next;
    return {};
}

/// Writes one stage as wanted.
// uses-cert: stamp GOLD D4BC-B8C2-D09A-DD60
std::expected<void, DspError> FeatureApplier::write(
    std::size_t stage, const EqStageSetting& setting)
{
    return EqStage::make(stage).and_then([this, &setting](EqStage found) {
        return setting ? eq_.setBand(found, *setting)
                       : eq_.restoreBand(found);
    });
}

}  // namespace dsp
