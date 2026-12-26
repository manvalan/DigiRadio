// uses-cert: stamp-file GOLD 5BC2-45FE-575C-A852
/// @file
/// A hold of the sound that may be taken before its gate exists.
#pragma once

#include <atomic>

#include "svc/sound_hold_port.hpp"

namespace composition {

/// Remembers the hold until the hold of the gate is attached, and takes it
/// then. Any task may hold while another attaches.
// uses-cert: stamp GOLD BF5A-297A-29F7-4CC7
class LateSoundHold final : public svc::ISoundHold {
public:
    /// Sends every later change to it, and holds it if the hold has been
    /// taken already; it must outlive this.
    void attach(svc::ISoundHold& target) noexcept;

    /// Takes the hold, now or at the attach.
    void hold() noexcept override;

    /// Lifts it, also before the attach.
    void release() noexcept override;

private:
    std::atomic<svc::ISoundHold*> target_{nullptr};
    std::atomic<bool> wanted_{false};
};

}  // namespace composition
