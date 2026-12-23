// uses-cert: stamp-file GOLD 1B6C-4439-FA51-2B94
/// @file
/// Keeps the wanted level of the stereo and bass effects and writes it on
/// the running program.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>

#include "dsp/adau_bus.hpp"
#include "dsp/audio_controls.hpp"
#include "dsp/boot_instant.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/enhance_level.hpp"
#include "dsp/enhancement_retry.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"

namespace dsp {

/// The effects whose level is kept.
enum class EnhanceTarget : std::uint8_t { Spread, BassBoost };

/// Every effect, in the order they are written again.
inline constexpr std::array kEnhanceTargets{
    EnhanceTarget::Spread, EnhanceTarget::BassBoost};

/// What is wanted of one effect.
// uses-cert: stamp GOLD 508D-2B25-43A2-81AD
struct EnhancementWish {
    /// Nothing while no level was ever chosen.
    std::optional<EnhanceLevel> wanted;
    /// Whether the chip surely holds the wanted level.
    bool written = false;
    /// Why the last write of it was not done; nothing otherwise.
    std::optional<DspError> failure{};
    /// The retries left after that failure.
    RetrySchedule retries{};
};

/// Owner of the wanted levels. It belongs to the task that owns the bus. An
/// effect whose cells may not hold the wanted level is stale, and written
/// again by retry() or reapply(). After a failed write retry() tries only as
/// often as RetrySchedule allows; a download or a command starts over. An
/// effect never chosen is never written.
// uses-cert: stamp GOLD 383D-048C-963F-6D77
class EnhancementApplier {
public:
    /// All three must outlive this object.
    // uses-cert: stamp GOLD 01D8-F59C-C722-4A3D
    EnhancementApplier(IAdauBus& bus, IDspDelay& delay,
                       AudioControls& controls) noexcept
        : writer_(bus, delay), silent_(writer_, delay, controls) {}

    /// Adopts the level and writes it. A level already wanted and written
    /// touches nothing, so the source is not muted for it. A failed write
    /// is returned and the effect stays stale.
    std::expected<void, DspError> change(
        EnhanceTarget target, EnhanceLevel level);

    /// Takes a stored level as wanted, not yet written. It writes nothing.
    /// Only before the tasks start.
    void seed(EnhanceTarget target, EnhanceLevel level) noexcept;

    /// For when the chip may have lost its program: every chosen effect
    /// becomes stale. It writes nothing.
    void invalidate() noexcept;

    /// Writes the stale effects; the first failure ends it and leaves the
    /// rest stale. With nothing stale it touches nothing.
    std::expected<void, DspError> reapply();

    /// One look of the task: writes each stale effect never tried, and each
    /// failed one whose retry is due. A failure is kept in staleCause().
    void retry(BootInstant now);

    /// Whether retry() still has something to write, now or later.
    [[nodiscard]] bool pending() const noexcept;

    /// Why an effect may not be on the chip: the failure of the last write
    /// of the first effect that has one; nothing otherwise.
    [[nodiscard]] std::optional<DspError> staleCause() const noexcept;

    /// The level wanted of an effect, if one was ever chosen.
    // uses-cert: stamp GOLD 760D-73BB-8378-4DB1
    [[nodiscard]] std::optional<EnhanceLevel> wanted(
        EnhanceTarget target) const noexcept
    {
        return wishes_[static_cast<std::size_t>(target)].wanted;
    }

private:
    std::expected<void, DspError> attempt(EnhanceTarget target);
    std::expected<void, DspError> write(
        EnhanceTarget target, EnhanceLevel level);
    EnhancementWish& wishFor(EnhanceTarget target) noexcept;

    SafeloadWriter writer_;
    SilentSection silent_;
    std::array<EnhancementWish, kEnhanceTargets.size()> wishes_{};
};

}  // namespace dsp
