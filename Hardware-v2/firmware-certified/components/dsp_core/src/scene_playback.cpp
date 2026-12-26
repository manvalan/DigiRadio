// uses-cert: stamp-file GOLD 2297-D0A6-ABA3-F084
/// @file
/// A change of scene and, after a failure, its way back.

#include "dsp/scene_playback.hpp"

#include <algorithm>
#include <cstddef>
#include <variant>

namespace dsp::mixer::scene {

namespace {

/// The steps written or tried: up to the failed one, which counts unless it
/// switches a power.
// uses-cert: stamp GOLD 95C0-D4BC-5326-A8B4
std::span<const SceneStep> attemptedOf(
    std::span<const SceneStep> steps, const SceneStep& failed)
{
    const auto at = static_cast<std::size_t>(
        std::ranges::find(steps, failed) - steps.begin());
    const bool switches = std::holds_alternative<SwitchOutputPower>(failed);
    return steps.first(switches ? at : at + 1);
}

}  // namespace

// uses-cert: stamp GOLD 6591-E093-B512-CF42
std::expected<void, DspError> ScenePlayback::play(const SceneMove& move)
{
    return settle().and_then(
        [this, &move]() -> std::expected<void, DspError> {
            const auto done = player_.play(move.from, move.steps);
            if (done) {
                return {};
            }
            undo_.emplace(undoOf(move.from,
                attemptedOf(move.steps, done.error().step), move.boost));
            static_cast<void>(settle());
            return std::unexpected(done.error().cause);
        });
}

// uses-cert: stamp GOLD DE04-0816-4FA1-1826
std::expected<void, DspError> ScenePlayback::settle()
{
    if (!undo_) {
        return {};
    }
    const auto done = player_.play(undo_->from, undo_->steps);
    if (!done) {
        return std::unexpected(done.error().cause);
    }
    undo_.reset();
    return {};
}

}  // namespace dsp::mixer::scene
