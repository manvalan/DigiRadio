// uses-cert: stamp-file GOLD FEC7-23DC-48D1-E2A3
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

/// A stale level that may still be written without being asked again.
// uses-cert: stamp GOLD 5ECD-29BA-74EF-F5EF
bool isOpen(const EnhancementWish& wish) noexcept
{
    return isStale(wish) && !(wish.failure && wish.retries.spent());
}

}  // namespace

// uses-cert: stamp GOLD 4EE4-7ABF-5C7D-A658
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

// uses-cert: stamp GOLD 9CDA-50CF-3483-B1F9
void EnhancementApplier::seed(
    EnhanceTarget target, EnhanceLevel level) noexcept
{
    wishFor(target) = {level};
}

// uses-cert: stamp GOLD AE90-E1FD-94F4-C1BD
void EnhancementApplier::invalidate() noexcept
{
    for (EnhancementWish& wish : wishes_) {
        wish.written = false;
        wish.failure.reset();
        wish.retries = {};
    }
}

// uses-cert: stamp GOLD CE50-0340-FB10-25AC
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

// uses-cert: stamp GOLD 346E-EA85-23B1-7587
void EnhancementApplier::retry(BootInstant now)
{
    for (const EnhanceTarget target : kEnhanceTargets) {
        EnhancementWish& wish = wishFor(target);
        if (!isOpen(wish)) {
            continue;
        }
        if (wish.failure) {
            wish.retries.start(now);
            if (!wish.retries.dueAt(now)) {
                continue;
            }
            wish.retries.take();
        }
        // A failure is kept with the wish.
        static_cast<void>(attempt(target));
    }
}

// uses-cert: stamp GOLD 7669-2A92-EEB8-2824
bool EnhancementApplier::pending() const noexcept
{
    return std::ranges::any_of(wishes_, isOpen);
}

// uses-cert: stamp GOLD 6C2F-68A5-BC99-FFB4
std::optional<DspError> EnhancementApplier::staleCause() const noexcept
{
    const auto* failed = std::ranges::find_if(wishes_,
        [](const EnhancementWish& wish) { return wish.failure.has_value(); });
    return failed == wishes_.end() ? std::nullopt : failed->failure;
}

/// Writes the wanted level of an effect and keeps how it went.
// uses-cert: stamp GOLD 249A-FFDC-0D8E-5FB1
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
// uses-cert: stamp GOLD BC6E-6C2D-B167-CDBE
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
// uses-cert: stamp GOLD 3FF0-51DE-884B-8B06
EnhancementWish& EnhancementApplier::wishFor(EnhanceTarget target) noexcept
{
    return wishes_[static_cast<std::size_t>(target)];
}

}  // namespace dsp
