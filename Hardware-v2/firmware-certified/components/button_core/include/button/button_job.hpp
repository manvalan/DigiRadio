// uses-cert: stamp-file GOLD BB52-41B1-AF4E-9BCF
/// @file
/// The button after the boot, as one step of the services loop.
#pragma once

#include <atomic>
#include <cstdint>

#include "boot/button.hpp"
#include "button/button_report.hpp"
#include "button/edge_source.hpp"
#include "button/gesture_reader.hpp"
#include "button/power_toggle.hpp"
#include "core/periodic.hpp"
#include "power/i_sleep_ask.hpp"

namespace button {

/// What the job acts through. All of it outlives the job.
// uses-cert: stamp GOLD 392B-F047-2815-C678
struct ButtonJobPorts {
    /// The edges of the button.
    IEdgeSource& edges;
    /// The on and off of a touch.
    PowerToggle& toggle;
    /// The light sleep of a long press.
    power::ISleepAsk& sleep;
};

/// Arms the edge source once the boot is complete, the recovery window is
/// over and the button reads released, then turns every touch into the
/// toggle. After lost edges it waits for a released button with no edge for
/// a whole round, so it never makes up a gesture.
// uses-cert: stamp GOLD 4B5B-2C87-B434-80E4
class ButtonJob final : public core::IPeriodic, public IButtonReport {
public:
    /// Takes the ports; touches nothing.
    explicit ButtonJob(const ButtonJobPorts& ports) noexcept;

    /// The boot is complete: from now the job may arm over the key, which
    /// must outlive it.
    void start(const boot::IButton& key) noexcept;

    /// One round: arm, wait for a release, or read the edges.
    void tick(core::Instant<core::ms> now) override;

    /// What the last touch did.
    [[nodiscard]] ToggleOutcome lastOutcome() const noexcept override;

    /// Times edges were lost.
    [[nodiscard]] std::uint32_t overflows() const noexcept override;

    /// Whether the interrupt is armed and touches are read.
    [[nodiscard]] bool armed() const noexcept override;

private:
    /// Where the job stands.
    enum class Phase : std::uint8_t {
        /// The source collects nothing yet.
        Unarmed,
        /// Edges were lost: a quiet released button is waited for.
        WaitingRelease,
        /// Touches are read.
        Reading,
    };

    /// Arms the source when everything allows it.
    void arm(core::Instant<core::ms> now);

    /// Drops what comes until a round with no edge and the key released.
    void waitForRelease();

    /// Takes a batch and acts on the touch it finishes.
    void read(core::Instant<core::ms> now);

    /// Toggles on a touch the edges finish; asks the sleep on a long press
    /// that cannot be the recovery hold.
    void act(std::span<const Edge> edges, core::Instant<core::ms> now);

    /// Counts a batch with lost edges.
    void count(Overflow overflow) noexcept;

    ButtonJobPorts ports_;
    std::atomic<const boot::IButton*> key_{nullptr};
    GestureReader reader_;
    std::atomic<Phase> phase_{Phase::Unarmed};
    std::atomic<ToggleOutcome> last_{ToggleOutcome::None};
    std::atomic<std::uint32_t> overflows_{0};
};

}  // namespace button
