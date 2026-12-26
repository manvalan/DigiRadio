// uses-cert: stamp-file GOLD 11D7-0136-2806-4267
/// @file
/// When the optical transmitter may be touched, from supply, update and core.

#include "dsp/chip_toslink_conditions.hpp"

namespace dsp {

// uses-cert: stamp GOLD DC5B-58EA-4E9A-9D07
std::optional<mixer::ToslinkRefusal> ChipToslinkConditions::refusal() const
{
    if (!power_.analogOn()) {
        return mixer::ToslinkRefusal::AnalogOff;
    }
    if (update_.inProgress()) {
        return mixer::ToslinkRefusal::OtaUpdate;
    }
    if (!probe_.check()) {
        return mixer::ToslinkRefusal::CoreNotRunning;
    }
    return std::nullopt;
}

}  // namespace dsp
