// uses-cert: stamp-file GOLD E171-8AD4-166E-CC82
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

// uses-cert: stamp GOLD 788F-5571-C804-6A5C
ButtonGesture GestureReader::feed(std::span<const Edge> edges,
                                  core::Instant<core::us> now) noexcept
{
    absorb(edges, now);
    return found_;
}

// uses-cert: stamp GOLD 187A-5D53-F073-0D03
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

// uses-cert: stamp GOLD 28CD-2A6D-1244-6436
void GestureReader::discard() noexcept
{
    believed_ = boot::ButtonLevel::Released;
    waiting_.reset();
    pressedAt_.reset();
}

// uses-cert: stamp GOLD 5D0A-9B74-5532-3C62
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

// uses-cert: stamp GOLD D9E6-9BD5-F991-3127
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

// uses-cert: stamp GOLD 00F9-85A4-0AE4-ECC0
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

// uses-cert: stamp GOLD 9F70-BC5F-31D3-3E34
std::optional<core::Instant<core::us>> GestureReader::lastPressedAt()
    const noexcept
{
    return std::nullopt;
}

}  // namespace button
