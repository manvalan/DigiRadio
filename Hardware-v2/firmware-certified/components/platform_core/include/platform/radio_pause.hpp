// uses-cert: stamp-file GOLD 673E-27B7-DE0B-A4CB
/// @file
/// A radio stack held still for the light sleep by its own task
/// (tasto-lungo-sonno.md, P7b).
#pragma once

#include <cstdint>

namespace platform {

/// Where a radio stack stands, as its owner publishes it.
enum class PauseState : std::uint8_t {
    /// Running, or not yet stopped after a request.
    Running,
    /// Stopped by a request, and staying so until a resume.
    Paused,
};

/// The pause of a radio stack. The commands only leave a request, so any
/// task may call them; the owner of the stack acts on its own task and
/// publishes the state.
// uses-cert: stamp GOLD 2EF7-D911-2762-0EFE
class IRadioPause {
public:
    /// Implementations are released through this interface.
    virtual ~IRadioPause() = default;

    /// Asks the owner to stop the stack and keep it stopped.
    virtual void requestPause() noexcept = 0;

    /// Asks the owner to start the stack again.
    virtual void requestResume() noexcept = 0;

    /// Where the stack stands now.
    [[nodiscard]] virtual PauseState state() const noexcept = 0;
};

}  // namespace platform
