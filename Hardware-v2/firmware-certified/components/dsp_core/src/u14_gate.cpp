// uses-cert: stamp-file GOLD 2647-D10D-6D23-A94C
/// @file
/// The conditions of a U14 operation.

#include "dsp/u14_gate.hpp"

namespace dsp {

// uses-cert: stamp GOLD C478-30F9-EC1E-6E4A
std::expected<void, U14Refusal> U14Gate::check() const
{
    if (!analog_.analogOn()) {
        return std::unexpected(U14Refusal::AnalogOff);
    }
    if (ota_.inProgress()) {
        return std::unexpected(U14Refusal::UpdateRunning);
    }
    if (bridge_.state() != BridgeState::Closed) {
        return std::unexpected(U14Refusal::BridgeActive);
    }
    return {};
}

}  // namespace dsp
