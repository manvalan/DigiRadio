// uses-cert: stamp-file GOLD 8424-456B-13CE-B8A3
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
// uses-cert: stamp GOLD 0B0E-7A1A-4ED9-0750
class GatedDspPins final : public IDspPins {
public:
    /// Both must outlive the object.
    // uses-cert: stamp GOLD 9534-500A-5124-F33E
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
