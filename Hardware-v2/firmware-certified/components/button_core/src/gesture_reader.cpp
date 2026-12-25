// uses-cert: stamp-file GOLD 232A-1338-5972-252C
/// @file
/// Debounce and measure of the presses.
#include "button/gesture_reader.hpp"

#include "button/button_constants.hpp"

namespace button {

namespace {

/// What a press of that length is.
// uses-cert: stamp GOLD 03E4-1501-0BED-3189
ButtonGesture gestureOf(core::Delay<core::us> held) noexcept
{
    if (held < core::convertTo<core::us>(kTapMin)) {
        return ButtonGesture::None;
    }
    if (held < core::convertTo<core::us>(kTapMax)) {
        return ButtonGesture::Tap;
    }
    return held < core::convertTo<core::us>(kLongPress)
               ? ButtonGesture::Ignored
               : ButtonGesture::Long;
}

}  // namespace

// uses-cert: stamp GOLD A954-3910-AC36-C7CC
ButtonGesture GestureReader::feed(std::span<const Edge> edges,
                                  core::Instant<core::us> now) noexcept
{
    absorb(edges, now);
    return found_;
}

// uses-cert: stamp GOLD E663-C420-0A49-B71F
void GestureReader::absorb(std::span<const Edge> edges,
                           core::Instant<core::us> now) noexcept
{
    found_ = ButtonGesture::None;
    for (const Edge& edge : edges) {
        settle(edge.at);
        note(edge);
    }
    settle(now);
}

// uses-cert: stamp GOLD BDF3-3392-A900-2B1A
void GestureReader::discard() noexcept
{
    believed_ = boot::ButtonLevel::Released;
    waiting_.reset();
    pressedAt_.reset();
}

// uses-cert: stamp GOLD E1D8-D5DD-B9A7-25A0
void GestureReader::settle(core::Instant<core::us> at) noexcept
{
    if (!waiting_ ||
        at - waiting_->at < core::convertTo<core::us>(kButtonStable)) {
        return;
    }
    const Edge believed = *waiting_;
    waiting_.reset();
    believed_ = believed.level;
    if (believed.level == boot::ButtonLevel::Pressed) {
        pressedAt_ = believed.at;
        return;
    }
    finish(believed.at);
}

// uses-cert: stamp GOLD 6680-AA8D-565D-1912
void GestureReader::finish(core::Instant<core::us> releasedAt) noexcept
{
    if (!pressedAt_) {
        return;
    }
    const ButtonGesture gesture = gestureOf(releasedAt - *pressedAt_);
    pressedAt_.reset();
    if (gesture != ButtonGesture::None) {
        found_ = gesture;
    }
}

// uses-cert: stamp GOLD 686B-1EA6-8E2C-F6A6
void GestureReader::note(const Edge& edge) noexcept
{
    if (edge.level == believed_) {
        waiting_.reset();
        return;
    }
    if (!waiting_) {
        waiting_ = edge;
    }
}

}  // namespace button
