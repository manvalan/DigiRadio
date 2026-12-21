// uses-cert: stamp-file GOLD C3E4-8D07-F428-23AF
/// @file
/// Run state read from the core status register.
#pragma once

#include "dsp/adau_registers.hpp"
#include "dsp/run_state.hpp"

namespace dsp {

/// Asks the chip on every query and keeps nothing: a bus failure or a silent
/// chip counts as not running.
// uses-cert: stamp GOLD AD36-5AA0-162C-BC54
class DspRunState : public IDspRunState {
public:
    /// Uses the registers, which must outlive this object.
    // uses-cert: stamp GOLD 5F1B-C627-F6E7-2DBF
    explicit DspRunState(const AdauRegisters& registers) noexcept
        : registers_(registers) {}

    /// True only when the core status reads "running".
    [[nodiscard]] bool running() const override;

private:
    const AdauRegisters& registers_;
};

}  // namespace dsp
