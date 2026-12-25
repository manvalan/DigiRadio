// uses-cert: stamp-file GOLD 54F1-AE81-FB91-FF0A
/// @file
/// Why nothing may open or raise the sound just now.
#pragma once

#include <atomic>
#include <cstdint>
#include <optional>

namespace dsp {

/// A reason to hold the sound; the first one listed is the one told.
enum class HoldReason : std::uint8_t {
    /// The ordered switch-off is under way.
    Stopping,
    /// The sleep timer is fading out.
    SleepFade,
    /// The chip is being loaded or is lent.
    DspDownload,
    /// A firmware image is being received.
    Ota,
    /// A restart is pending; nothing holds it yet.
    Restart,
};

/// The reasons in force. Any task may call it. Each reason has one holder,
/// which is the one that releases it.
// uses-cert: stamp GOLD EB7A-0F49-1434-EF65
class SoundHold {
public:
    /// Puts a reason in force; holding it again changes nothing.
    void hold(HoldReason reason) noexcept;

    /// Lifts a reason; the others stay.
    void release(HoldReason reason) noexcept;

    /// The first reason in force, nothing when the sound is free.
    [[nodiscard]] std::optional<HoldReason> reason() const noexcept;

private:
    std::atomic<std::uint8_t> held_{0};
};

}  // namespace dsp
