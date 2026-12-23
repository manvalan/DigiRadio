// uses-cert: stamp-file GOLD 0897-ABB0-342B-C22B
/// @file
/// Keeps the wanted level of the stereo and bass effects and writes it on
/// the running program.

#include "dsp/enhancement_applier.hpp"

#include "dsp/bass_boost.hpp"
#include "dsp/stereo_image.hpp"

namespace dsp {

// uses-cert: stamp GOLD A771-1374-D52E-3592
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

// uses-cert: stamp GOLD F9E6-E5F1-1BDB-83BB
void EnhancementApplier::seed(
    EnhanceTarget target, EnhanceLevel level) noexcept
{
    wishFor(target) = {level, false};
}

// uses-cert: stamp GOLD CE0A-4E20-EA2D-2C31
void EnhancementApplier::invalidate() noexcept
{
    for (EnhancementWish& wish : wishes_) {
        wish.written = false;
    }
}

// uses-cert: stamp GOLD D08C-E0B6-DAC7-6C9F
std::expected<void, DspError> EnhancementApplier::reapply()
{
    for (const EnhanceTarget target : kEnhanceTargets) {
        EnhancementWish& wish = wishFor(target);
        if (wish.written || !wish.wanted) {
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

/// Writes the cells of one effect.
// uses-cert: stamp GOLD CBEA-F281-89BF-0F52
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
// uses-cert: stamp GOLD 5F15-852B-C275-D4AD
EnhancementWish& EnhancementApplier::wishFor(EnhanceTarget target) noexcept
{
    return wishes_[static_cast<std::size_t>(target)];
}

}  // namespace dsp
