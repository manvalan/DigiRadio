// uses-cert: stamp-file GOLD E46F-26F3-57FE-3E75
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

// uses-cert: stamp GOLD E70C-D553-C4D9-E2FB
std::expected<void, DspError> ScenePlayback::play(const SceneMove& move)
{
    return settle().and_then(
        [this, &move]() -> std::expected<void, DspError> {
            const auto done = player_.play(move.from, move.steps);
            if (done) {
                return {};
            }
            undo_.emplace(undoOf(move.from,
                {attemptedOf(move.steps, done.error().step),
                    done.error().reached},
                move.boost));
            static_cast<void>(settle());
            return std::unexpected(done.error().cause);
        });
}

// uses-cert: stamp GOLD 524E-66D7-45C8-630B
std::expected<void, DspError> ScenePlayback::settle()
{
    if (!undo_) {
        return {};
    }
    const auto done =
        writeReachedAgain().and_then([this] { return goBack(); });
    if (done) {
        undo_.reset();
    }
    return done;
}

// uses-cert: stamp GOLD 2857-ED05-6A06-17C1
std::expected<void, DspError> ScenePlayback::writeReachedAgain()
{
    if (!undo_->again) {
        return {};
    }
    const auto done = player_.play(undo_->from, {&*undo_->again, 1});
    if (!done) {
        return std::unexpected(done.error().cause);
    }
    undo_->again.reset();
    return {};
}

// uses-cert: stamp GOLD 4800-F823-3B0F-FCA0
std::expected<void, DspError> ScenePlayback::goBack()
{
    for (const SceneStep& step : undo_->steps) {
        const auto done = player_.play(undo_->from, {&step, 1});
        if (!done) {
            if (done.error().reached) {
                startFromReached(*undo_, step, *done.error().reached);
            }
            return std::unexpected(done.error().cause);
        }
        noteWritten(*undo_, step);
    }
    return {};
}

}  // namespace dsp::mixer::scene
