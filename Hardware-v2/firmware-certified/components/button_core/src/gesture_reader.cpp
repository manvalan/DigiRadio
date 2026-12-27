// uses-cert: stamp-file GOLD 9B42-2179-5B53-CEA2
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

// uses-cert: stamp GOLD 6881-05F9-55DD-291E
ButtonGesture GestureReader::feed(std::span<const Edge> edges,
                                  core::Instant<core::us> now) noexcept
{
    absorb(edges, now);
    return found_;
}

// uses-cert: stamp GOLD 4C34-9569-8899-DA7E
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

// uses-cert: stamp GOLD 6FA2-44CA-75D3-F5D1
void GestureReader::discard() noexcept
{
    believed_ = boot::ButtonLevel::Released;
    waiting_.reset();
    pressedAt_.reset();
}

// uses-cert: stamp GOLD 66EC-C46E-2EB4-0254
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

// uses-cert: stamp GOLD DD41-4285-755A-077E
void GestureReader::finish(core::Instant<core::us> releasedAt) noexcept
{
    if (!pressedAt_) {
        return;
    }
    const core::Instant<core::us> pressedAt = *pressedAt_;
    const ButtonGesture gesture = gestureOf(releasedAt - pressedAt);
    pressedAt_.reset();
    if (gesture != ButtonGesture::None) {
        found_ = gesture;
        lastPressedAt_ = pressedAt;
    }
}

// uses-cert: stamp GOLD 77FC-9920-0B7E-7865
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

// uses-cert: stamp GOLD F638-BFBE-D91B-DF6F
std::optional<core::Instant<core::us>> GestureReader::lastPressedAt()
    const noexcept
{
    return lastPressedAt_;
}

}  // namespace button
