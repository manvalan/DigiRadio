// uses-cert: stamp-file GOLD 914F-660A-E331-A102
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
// uses-cert: stamp GOLD 74DD-BD5D-694F-0844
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

    /// The word of the last check, for diagnosis.
    // uses-cert: stamp GOLD 5EDD-3605-208C-0427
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
