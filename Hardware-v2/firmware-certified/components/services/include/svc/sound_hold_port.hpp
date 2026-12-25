// uses-cert: stamp-file GOLD 2C5C-E9AC-EB73-D11E
/// @file
/// How a service says that the sound must not be opened or raised.
#pragma once

namespace svc {

/// One reason to hold the sound, kept by its one holder. Any task may call
/// it, and calling twice changes nothing.
// uses-cert: stamp GOLD 843F-5A65-BCB5-1269
class ISoundHold {
public:
    /// Implementations are released through their owners.
    virtual ~ISoundHold() = default;

    /// From now on only closing and lowering writes pass.
    virtual void hold() noexcept = 0;

    /// Lifts this reason.
    virtual void release() noexcept = 0;
};

}  // namespace svc
