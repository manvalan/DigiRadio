// uses-cert: stamp-file GOLD 4D58-DC96-8235-7AB8
/// @file
/// Whether the gauge answered after the boot: a board without one leaves
/// its battery unmanaged.
#pragma once

#include <atomic>
#include <cstdint>

#include "core/point.hpp"
#include "power/max17048.hpp"

namespace power {

/// What is known of the gauge since the boot.
enum class GaugeAtStartState : std::uint8_t {
    /// The window after the boot is not over and the gauge has not answered.
    Pending,
    /// The gauge answered at least once.
    Seen,
    /// The window is over and the gauge never answered.
    NeverSeen,
};

/// Remembers whether the MAX17048 answered after the boot. A gauge that
/// answers once makes it Seen for good, so that a later missed reading
/// never turns a board with a gauge into one without; a gauge silent for
/// the whole of kGaugeStartWindow makes it NeverSeen, which a later answer
/// still lifts to Seen.
// uses-cert: stamp GOLD 2FCC-2874-CEA0-D0A0
class GaugeAtStart {
public:
    /// Takes in the presence read in the round at this instant.
    void observe(GaugePresence presence, core::Instant<core::ms> now) noexcept;

    /// What is known of the gauge now.
    // uses-cert: stamp GOLD A6E1-4C01-D724-76DE
    [[nodiscard]] GaugeAtStartState state() const noexcept
    {
        return state_;
    }

private:
    std::atomic<GaugeAtStartState> state_{GaugeAtStartState::Pending};
};

}  // namespace power
