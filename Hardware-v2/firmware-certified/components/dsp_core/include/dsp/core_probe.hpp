// uses-cert: stamp-file GOLD E1F7-BB04-B6F1-BC5B
/// @file
/// Core probe over the core status register.
#pragma once

#include <expected>
#include <optional>

#include "dsp/adau_registers.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Asks the chip on every check and never answers from memory: a bus failure
/// or a silent chip never counts as running. The last word is only kept to be
/// told.
// uses-cert: stamp GOLD 3258-08A0-DA6D-F55C
class CoreProbe final : public ICoreProbe {
public:
    /// Uses the registers, which must outlive this object.
    // uses-cert: stamp GOLD A706-5B31-888B-03CE
    explicit CoreProbe(const AdauRegisters& registers) noexcept
        : registers_(registers) {}

    /// Unhealthy for a silent chip, CoreNotRunning for an idle state, the
    /// cause of the bus when the read fails.
    [[nodiscard]] std::expected<CoreStatusWord, DspError>
    check() const override;

    /// The word of the last check, for diagnosis.
    // uses-cert: stamp GOLD 88A3-160C-9CBA-2B69
    [[nodiscard]] std::optional<CoreStatusWord> lastRead() const override
    {
        return lastRead_;
    }

private:
    const AdauRegisters& registers_;
    /// Written by check(), in the task that owns the bus.
    mutable std::optional<CoreStatusWord> lastRead_{};
};

}  // namespace dsp
