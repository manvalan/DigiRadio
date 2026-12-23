// uses-cert: stamp-file GOLD 1FB4-12E6-E7A9-31B8
/// @file
/// Core probe over the core status register.
#pragma once

#include <expected>

#include "dsp/adau_registers.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Asks the chip on every check and keeps nothing: a bus failure or a silent
/// chip never counts as running.
// uses-cert: stamp GOLD 96A0-A4F6-7A49-29BB
class CoreProbe final : public ICoreProbe {
public:
    /// Uses the registers, which must outlive this object.
    // uses-cert: stamp GOLD 19B0-DD46-0FD0-C83F
    explicit CoreProbe(const AdauRegisters& registers) noexcept
        : registers_(registers) {}

    /// Unhealthy for a silent chip, CoreNotRunning for an idle state, the
    /// cause of the bus when the read fails.
    [[nodiscard]] std::expected<CoreStatusWord, DspError>
    check() const override;

private:
    const AdauRegisters& registers_;
};

}  // namespace dsp
