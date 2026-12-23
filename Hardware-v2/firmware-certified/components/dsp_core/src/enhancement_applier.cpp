// uses-cert: stamp-file GOLD 7282-5418-3253-BEA7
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

// uses-cert: stamp GOLD AD64-F25B-FA2E-5AB7
std::expected<void, DspError> EnhancementApplier::change(
    EnhanceTarget target, EnhanceLevel level)
{
    EnhancementWish& wish = wishFor(target);
    if (wish.written && wish.wanted == level) {
        return {};
    }
    // Adopted before the write: a failure may leave the cells half
    // written, so the effect stays stale.
    wish = {level};
    return attempt(target);
}

// uses-cert: stamp GOLD EC36-2262-F1EC-E008
void EnhancementApplier::seed(
    EnhanceTarget target, EnhanceLevel level) noexcept
{
    wishFor(target) = {level};
}

// uses-cert: stamp GOLD AC36-5C08-8403-C151
void EnhancementApplier::invalidate() noexcept
{
    for (EnhancementWish& wish : wishes_) {
        wish.written = false;
        wish.failure.reset();
    }
}

// uses-cert: stamp GOLD E8EB-6BF8-FD56-9118
std::expected<void, DspError> EnhancementApplier::reapply()
{
    for (const EnhanceTarget target : kEnhanceTargets) {
        if (!isStale(wishFor(target))) {
            continue;
        }
        const auto done = attempt(target);
        if (!done) {
            return done;
        }
    }
    return {};
}

// uses-cert: stamp GOLD 09A3-17B8-46CC-1367
bool EnhancementApplier::pending() const noexcept
{
    return std::ranges::any_of(wishes_, isStale);
}

// uses-cert: stamp GOLD 7675-11EF-6E4D-A305
std::optional<DspError> EnhancementApplier::staleCause() const noexcept
{
    const auto* failed = std::ranges::find_if(wishes_,
        [](const EnhancementWish& wish) { return wish.failure.has_value(); });
    return failed == wishes_.end() ? std::nullopt : failed->failure;
}

/// Writes the wanted level of an effect and keeps how it went.
// uses-cert: stamp GOLD 82BB-6110-B0E7-B159
std::expected<void, DspError> EnhancementApplier::attempt(
    EnhanceTarget target)
{
    EnhancementWish& wish = wishFor(target);
    const auto done = write(target, *wish.wanted);
    wish.written = done.has_value();
    wish.failure = done ? std::nullopt : std::optional{done.error()};
    return done;
}

/// Writes the cells of one effect.
// uses-cert: stamp GOLD CEDE-4CE3-1AC5-E7F0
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
// uses-cert: stamp GOLD A665-F14F-B585-A0A1
EnhancementWish& EnhancementApplier::wishFor(EnhanceTarget target) noexcept
{
    return wishes_[static_cast<std::size_t>(target)];
}

}  // namespace dsp
