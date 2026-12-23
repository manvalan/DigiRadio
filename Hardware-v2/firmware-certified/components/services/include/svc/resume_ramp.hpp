// uses-cert: stamp-file GOLD 80FA-3F6E-F66D-E73D
/// @file
/// The volume that climbs back after a power-on, from the start-up ceiling
/// to the saved volume, one step each round of the services loop.
#pragma once

#include <mutex>
#include <optional>

#include "core/periodic.hpp"
#include "core/unit_ranges.hpp"
#include "svc/volume_port.hpp"

namespace svc {

/// The climb as the restore and the listener drive it.
// uses-cert: stamp GOLD 7E65-552A-EA84-AF7C
class IResumeRamp {
public:
    /// Lets the concrete ramp release its resources.
    virtual ~IResumeRamp() = default;

    /// Forgets climb and cancel: the next start climbs again.
    virtual void arm() = 0;

    /// Climbs towards the saved volume, the start-up one being set already.
    virtual void start(core::VolumeLevel saved) = 0;

    /// Ends the climb until arm; on return no step is being set.
    virtual void cancel() = 0;
};

/// Sets the steps through the volume port, never saving anything. Any task
/// may cancel it while the services task ticks it.
// uses-cert: stamp GOLD D720-757A-6F48-F791
class ResumeRamp final : public IResumeRamp, public core::IPeriodic {
public:
    /// The volume port must outlive this.
    explicit ResumeRamp(IVolume& volume) noexcept;

    /// Forgets climb and cancel.
    void arm() override;

    /// Climbs from min(saved, start-up ceiling) to min(saved, resume
    /// ceiling); nothing to do when they are the same, or after a cancel.
    void start(core::VolumeLevel saved) override;

    /// Ends the climb until arm.
    void cancel() override;

    /// Sets the next step; one the port does not take is asked again. The
    /// first tick after start sets none, so that the loop may tick it after
    /// the restore.
    void tick(core::Instant<core::ms> now) override;

private:
    /// Where the climb is and where it ends.
    // uses-cert: stamp GOLD F059-D5E7-5FE7-7EB5
    struct Climb {
        core::VolumeLevel at;
        core::VolumeLevel to;
        /// Still in the round that started it: no step yet.
        bool fresh{true};
    };

    IVolume& volume_;
    std::mutex mutex_;
    std::optional<Climb> climb_;
    bool cancelled_{false};
};

}  // namespace svc
