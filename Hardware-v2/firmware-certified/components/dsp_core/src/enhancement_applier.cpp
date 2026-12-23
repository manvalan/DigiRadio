// uses-cert: stamp-file GOLD 9EB8-83F1-D5B3-8679
/// @file
/// Keeps the wanted level of the stereo and bass effects and writes it on
/// the running program.

#include "dsp/enhancement_applier.hpp"

#include "dsp/bass_boost.hpp"
#include "dsp/stereo_image.hpp"

namespace dsp {

// uses-cert: stamp GOLD 2AEA-A9AE-CCCD-7E72
std::expected<void, DspError> EnhancementApplier::change(
    EnhanceTarget target, EnhanceLevel level)
{
    EnhancementWish& wish = wishFor(target);
    if (wish.written && wish.wanted == level) {
        return {};
    }
    return write(target, level).transform([&wish, level] {
        wish = {level, true};
    });
}

// uses-cert: stamp GOLD 88F8-09DF-38F1-6FD2
void EnhancementApplier::seed(
    EnhanceTarget target, EnhanceLevel level) noexcept
{
    wishFor(target) = {level, false};
}

// uses-cert: stamp GOLD 511C-2385-659A-5A29
void EnhancementApplier::invalidate() noexcept
{
    for (EnhancementWish& wish : wishes_) {
        wish.written = false;
    }
}

// uses-cert: stamp GOLD 4148-7C0E-ED41-4DCE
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
// uses-cert: stamp GOLD 5CC8-FD60-99AB-832C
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
// uses-cert: stamp GOLD 10CB-0734-76BA-5808
EnhancementWish& EnhancementApplier::wishFor(EnhanceTarget target) noexcept
{
    return wishes_[static_cast<std::size_t>(target)];
}

}  // namespace dsp
