// uses-cert: stamp-file GOLD 055C-2296-D670-5E49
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
    /// The standby is taken: only a command of the user ends it.
    Standby,
};

/// The reasons in force. Any task may call it. Each reason is released by
/// one holder only; Standby is taken by every path into the standby and
/// released by the one that wakes it.
// uses-cert: stamp GOLD 7B12-F71E-68F7-43E4
class SoundHold {
public:
    /// Puts a reason in force; holding it again changes nothing.
    void hold(HoldReason reason) noexcept;

    /// Lifts a reason; the others stay.
    void release(HoldReason reason) noexcept;

    /// The first reason in force, nothing when the sound is free.
    [[nodiscard]] std::optional<HoldReason> reason() const noexcept;

    /// Whether this reason is in force now, also behind one told first.
    /// It only reads: by the time the caller acts the answer may be old, so
    /// it tells how things were and never decides an opening.
    [[nodiscard]] bool holds(HoldReason reason) const noexcept;

private:
    std::atomic<std::uint8_t> held_{0};
};

}  // namespace dsp
