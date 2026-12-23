// uses-cert: stamp-file GOLD 1958-EA35-E512-E383
/// @file
/// Keeps the wanted level of the stereo and bass effects and writes it on
/// the running program.

#include "dsp/enhancement_applier.hpp"

#include <algorithm>

#include "dsp/bass_boost.hpp"
#include "dsp/stereo_image.hpp"

namespace dsp {

namespace {

/// A chosen level the chip may not hold.
// uses-cert: stamp GOLD 0BB9-A4BB-3AF7-03F2
bool isStale(const EnhancementWish& wish) noexcept
{
    return wish.wanted && !wish.written;
}

}  // namespace

// uses-cert: stamp GOLD 4FA1-60D6-0823-9278
std::expected<void, DspError> EnhancementApplier::change(
    EnhanceTarget target, EnhanceLevel level)
{
    EnhancementWish& wish = wishFor(target);
    if (wish.written && wish.wanted == level) {
        return {};
    }
    // Adopted before the write: a failure may leave the cells half
    // written, so the effect stays stale.
    wish = {level, false};
    return write(target, level).transform([&wish] { wish.written = true; });
}

// uses-cert: stamp GOLD EC56-C5EC-93AB-5AA0
void EnhancementApplier::seed(
    EnhanceTarget target, EnhanceLevel level) noexcept
{
    wishFor(target) = {level, false};
}

// uses-cert: stamp GOLD 2EB2-CE2B-272A-9741
void EnhancementApplier::invalidate() noexcept
{
    for (EnhancementWish& wish : wishes_) {
        wish.written = false;
    }
}

// uses-cert: stamp GOLD F26B-11D3-82F4-42C1
std::expected<void, DspError> EnhancementApplier::reapply()
{
    for (const EnhanceTarget target : kEnhanceTargets) {
        EnhancementWish& wish = wishFor(target);
        if (!isStale(wish)) {
            continue;
        }
        const auto done = write(target, *wish.wanted);
        if (!done) {
            return done;
        }
        wish.written = true;
    }
    return {};
}

// uses-cert: stamp GOLD 6FDD-8F9D-8F8D-806B
bool EnhancementApplier::pending() const noexcept
{
    return std::ranges::any_of(wishes_, isStale);
}

/// Writes the cells of one effect.
// uses-cert: stamp GOLD F994-83E1-C271-D179
std::expected<void, DspError> EnhancementApplier::write(
    EnhanceTarget target, EnhanceLevel level)
{
    switch (target) {
    case EnhanceTarget::Spread:
        return StereoImage{writer_}.setSpread(level);
    case EnhanceTarget::BassBoost:
        break;
    }
    return BassBoost{writer_, silent_}.set(level);
}

/// The wish kept for an effect.
// uses-cert: stamp GOLD A3E3-A448-C3A1-EA3D
EnhancementWish& EnhancementApplier::wishFor(EnhanceTarget target) noexcept
{
    return wishes_[static_cast<std::size_t>(target)];
}

}  // namespace dsp
