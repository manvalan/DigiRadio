// uses-cert: stamp-file GOLD 2903-E4C5-7C68-74AE
/// @file
/// Which SigmaStudio+ requests may reach the chip. Pure decisions.
#pragma once

#include <expected>

#include "dsp/analog_power.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/sigma_protocol.hpp"

namespace dsp {

/// Lets through only transfers on the DSP, inside the zones of
/// kImageZones, while the analog supply is on. It asks the supply, not the
/// run state of the core, which a download stops. A foreign program that
/// runs on the DSP can drive the DSP's own master port: no filter on
/// addresses prevents that.
// uses-cert: stamp GOLD 3862-4E68-BB36-50C8
class SigmaPolicy {
public:
    /// Uses the supply state, which must outlive this object.
    // uses-cert: stamp GOLD BCC4-96F0-2FB1-4A67
    explicit SigmaPolicy(const IAnalogPower& power) noexcept
        : power_(power) {}

    /// NotPowered while the supply is off; BadArgument for another chip,
    /// a range outside the zones or a safeload outside data memory.
    [[nodiscard]] std::expected<void, DspError> admits(
        const SigmaRequest& request) const;

    /// True when the write puts a program other than the firmware's on the
    /// chip: it reaches program memory or SOFT_RESET.
    [[nodiscard]] static bool bringsForeignProgram(const SigmaWrite& write);

private:
    const IAnalogPower& power_;
};

}  // namespace dsp
