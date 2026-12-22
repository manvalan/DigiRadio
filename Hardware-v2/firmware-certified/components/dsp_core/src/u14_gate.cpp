// uses-cert: stamp-file GOLD 39BA-6F81-A381-2639
/// @file
/// The conditions of a U14 operation.

#include "dsp/u14_gate.hpp"

namespace dsp {

// uses-cert: stamp GOLD EF2B-3485-B1E6-358E
std::expected<void, U14Refusal> U14Gate::check() const
{
    if (!analog_.analogOn()) {
        return std::unexpected(U14Refusal::AnalogOff);
    }
    if (ota_.inProgress()) {
        return std::unexpected(U14Refusal::UpdateRunning);
    }
    if (bridge_.state() == BridgeState::Open) {
        return std::unexpected(U14Refusal::BridgeActive);
    }
    return {};
}

}  // namespace dsp
