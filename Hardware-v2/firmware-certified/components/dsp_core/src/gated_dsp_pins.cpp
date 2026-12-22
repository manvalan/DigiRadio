// uses-cert: stamp-file GOLD F49C-41FD-D721-3803
/// @file
/// Start pins that are driven only with the analog supply on.

#include "dsp/gated_dsp_pins.hpp"

namespace dsp {

// uses-cert: stamp GOLD E515-B64D-E0C4-26DD
std::expected<void, DspError> GatedDspPins::holdReset()
{
    return requirePower().and_then([this] { return inner_.holdReset(); });
}

// uses-cert: stamp GOLD F5E8-3255-9807-A01C
std::expected<void, DspError> GatedDspPins::releaseReset()
{
    return requirePower().and_then([this] { return inner_.releaseReset(); });
}

// uses-cert: stamp GOLD 8589-1A97-0AFB-6E3E
std::expected<void, DspError> GatedDspPins::holdSelfBootLow()
{
    return requirePower().and_then(
        [this] { return inner_.holdSelfBootLow(); });
}

// uses-cert: stamp GOLD DAFB-53E8-F506-1562
std::expected<void, DspError> GatedDspPins::releaseSelfBoot()
{
    return inner_.releaseSelfBoot();
}

// uses-cert: stamp GOLD 66F7-365A-1C85-0B40
std::expected<void, DspError> GatedDspPins::releaseAll()
{
    return inner_.releaseAll();
}

// uses-cert: stamp GOLD DE21-08A9-DB92-EF7B
std::expected<void, DspError> GatedDspPins::requirePower() const
{
    if (!power_.analogOn()) {
        return std::unexpected(DspError::NotPowered);
    }
    return {};
}

}  // namespace dsp
