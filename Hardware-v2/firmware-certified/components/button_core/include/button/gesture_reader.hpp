// uses-cert: stamp-file GOLD 21F5-B1DE-84E7-C12D
/// @file
/// From the edges of the button to its gestures.
#pragma once

#include <optional>
#include <span>

#include "button/button_types.hpp"

namespace button {

/// Believes a level once the opposite edge has not come for kButtonStable,
/// and measures a press between the two edges it believes. It starts from a
/// released button: a press already held when the edges begin is never a
/// gesture.
// uses-cert: stamp GOLD F292-4BB0-453F-2CE1
class GestureReader {
public:
    /// Takes the edges seen since the last call, oldest first, and the time
    /// now. Says what press finished, if one did.
    [[nodiscard]] ButtonGesture feed(std::span<const Edge> edges,
                                     core::Instant<core::us> now) noexcept;

    /// Forgets the press under way and starts again from released.
    void discard() noexcept;

    /// When the last finished press began, if one finished.
    [[nodiscard]] std::optional<core::Instant<core::us>> lastPressedAt()
        const noexcept;

private:
    /// Runs the edges and the time now through the debounce.
    void absorb(std::span<const Edge> edges,
                core::Instant<core::us> now) noexcept;

    /// Believes the waiting edge once it is old enough at that instant.
    void settle(core::Instant<core::us> at) noexcept;

    /// Measures the press whose release is believed.
    void finish(core::Instant<core::us> releasedAt) noexcept;

    /// Starts or cancels the wait that an edge asks for.
    void note(const Edge& edge) noexcept;

    boot::ButtonLevel believed_{boot::ButtonLevel::Released};
    /// First edge away from the believed level, not yet believed.
    std::optional<Edge> waiting_;
    /// Edge of the press under way.
    std::optional<core::Instant<core::us>> pressedAt_;
    /// The gesture finished in the current call.
    ButtonGesture found_{ButtonGesture::None};
    /// Edge of the last press that finished as a gesture.
    std::optional<core::Instant<core::us>> lastPressedAt_;
};

}  // namespace button
