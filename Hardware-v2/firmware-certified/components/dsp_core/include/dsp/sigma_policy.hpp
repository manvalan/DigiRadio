// uses-cert: stamp-file GOLD 5211-B3CE-9FD1-1DBA
/// @file
/// Which SigmaStudio+ requests may reach the chip. Pure decisions.
#pragma once

#include <expected>

#include "dsp/analog_power.hpp"
#include "dsp/bridge_types.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/sigma_protocol.hpp"

namespace dsp {

/// Lets through only transfers on the DSP, inside the zones of
/// kImageZones, while the analog supply is on. No write reaches the master
/// port pin registers, and in BridgeScope::Parameters a write stays in data
/// memory. It asks the supply, not the
/// run state of the core, which a download stops. A foreign program that
/// runs on the DSP can drive the DSP's own master port: no filter on
/// addresses prevents that.
// uses-cert: stamp GOLD A5DA-1780-1722-C420
class SigmaPolicy {
public:
    /// Uses the supply state, which must outlive this object.
    // uses-cert: stamp GOLD FC18-630A-4F53-007A
    explicit SigmaPolicy(const IAnalogPower& power) noexcept
        : power_(power) {}

    /// NotPowered while the supply is off; BadArgument for another chip,
    /// a range outside the zones, a write the scope does not allow or a
    /// safeload outside data memory.
    [[nodiscard]] std::expected<void, DspError> admits(
        const SigmaRequest& request, BridgeScope scope) const;

    /// True when the write puts a program other than the firmware's on the
    /// chip: it reaches program memory or SOFT_RESET.
    [[nodiscard]] static bool bringsForeignProgram(const SigmaWrite& write);

private:
    const IAnalogPower& power_;
};

}  // namespace dsp
