// uses-cert: stamp-file GOLD 011B-D836-7FD2-0021
/// @file
/// Start pins that are driven only with the analog supply on.

#include "dsp/gated_dsp_pins.hpp"

namespace dsp {

// uses-cert: stamp GOLD 43C5-166E-9E50-311B
std::expected<void, DspError> GatedDspPins::holdReset()
{
    return requirePower().and_then([this] { return inner_.holdReset(); });
}

// uses-cert: stamp GOLD 8723-D458-68E8-21BA
std::expected<void, DspError> GatedDspPins::releaseReset()
{
    return requirePower().and_then([this] { return inner_.releaseReset(); });
}

// uses-cert: stamp GOLD D80F-0775-D29E-41FA
std::expected<void, DspError> GatedDspPins::holdSelfBootLow()
{
    return requirePower().and_then(
        [this] { return inner_.holdSelfBootLow(); });
}

// uses-cert: stamp GOLD DDAA-DF3B-8382-A65B
std::expected<void, DspError> GatedDspPins::releaseSelfBoot()
{
    return inner_.releaseSelfBoot();
}

// uses-cert: stamp GOLD 61AD-7604-D07B-66AC
std::expected<void, DspError> GatedDspPins::releaseAll()
{
    return inner_.releaseAll();
}

// uses-cert: stamp GOLD 07F1-3512-1300-B1A4
std::expected<void, DspError> GatedDspPins::requirePower() const
{
    if (!power_.analogOn()) {
        return std::unexpected(DspError::NotPowered);
    }
    return {};
}

}  // namespace dsp
