// uses-cert: stamp-file GOLD D7AA-A1FC-1D59-6CE0
/// @file
/// Start pins that are driven only with the analog supply on.
#pragma once

#include <expected>

#include "dsp/analog_power.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/dsp_pins.hpp"

namespace dsp {

/// Asks the supply before every level it drives, so that no voltage goes
/// into an unpowered chip. Letting go of a line is always forwarded.
// uses-cert: stamp GOLD 7701-47A0-5D46-1C04
class GatedDspPins final : public IDspPins {
public:
    /// Both must outlive the object.
    // uses-cert: stamp GOLD BC6F-1423-9EAC-AC24
    GatedDspPins(IDspPins& inner, const IAnalogPower& power) noexcept
        : inner_(inner), power_(power) {}

    /// NotPowered with the supply off.
    std::expected<void, DspError> holdReset() override;

    /// NotPowered with the supply off.
    std::expected<void, DspError> releaseReset() override;

    /// NotPowered with the supply off.
    std::expected<void, DspError> holdSelfBootLow() override;

    /// Always forwarded.
    std::expected<void, DspError> releaseSelfBoot() override;

    /// Always forwarded.
    std::expected<void, DspError> releaseAll() override;

private:
    [[nodiscard]] std::expected<void, DspError> requirePower() const;

    IDspPins& inner_;
    const IAnalogPower& power_;
};

}  // namespace dsp
