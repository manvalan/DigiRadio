// uses-cert: stamp-file GOLD C074-3376-34F9-BAA9
/// @file
/// The real electrical endpoint, for the tests that serve the real ones.
#pragma once

#include "api/electrical_endpoint.hpp"

namespace net_shell_test {

/// The loads of a board that is off.
// uses-cert: stamp GOLD 2672-5F2F-DF2D-53A8
class OffLoads final : public power::ILoadsView {
public:
    /// Analog off, nobody listening.
    // uses-cert: stamp GOLD 9EE7-3ABB-1E36-FC62
    [[nodiscard]] power::Loads loads() const override
    {
        return {power::AnalogState::Off, power::ListeningState::Off};
    }
};

/// The real electrical endpoint over an empty history.
// uses-cert: stamp GOLD FE70-C0DE-90AA-5547
struct ElectricalSide {
    /// Builds the route over the gate and the status cell of the battery
    /// reading.
    // uses-cert: stamp GOLD 4E07-F7C6-DD00-7500
    ElectricalSide(const api::ICommandGate& gate,
                   const power::PowerStatusCell& status)
        : reading{{status, history, loads, gate}}
    {
    }

    /// The history.
    power::HistoryCell history;
    /// The loads.
    OffLoads loads;
    /// The route.
    api::ElectricalEndpoint reading;
};

}  // namespace net_shell_test
