// uses-cert: stamp-file GOLD AB65-F3D2-148C-D24D
/// @file
/// The conditions of a U14 operation.

#include "dsp/u14_gate.hpp"

namespace dsp {

// uses-cert: stamp GOLD E93B-5A81-22B0-51FE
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
