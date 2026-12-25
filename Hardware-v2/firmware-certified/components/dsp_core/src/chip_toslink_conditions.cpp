// uses-cert: stamp-file GOLD 67FE-ACFA-E5F6-C110
/// @file
/// When the optical transmitter may be touched, from supply and core.

#include "dsp/chip_toslink_conditions.hpp"

namespace dsp {

// uses-cert: stamp GOLD 9BE5-C56A-7926-FCB9
std::optional<mixer::ToslinkRefusal> ChipToslinkConditions::refusal() const
{
    if (!power_.analogOn()) {
        return mixer::ToslinkRefusal::AnalogOff;
    }
    if (!probe_.check()) {
        return mixer::ToslinkRefusal::CoreNotRunning;
    }
    return std::nullopt;
}

}  // namespace dsp
