// uses-cert: stamp-file GOLD 935C-EDAD-C723-E66C
/// @file
/// Reads the S/PDIF transmitter registers for who asks. It writes nothing.
#pragma once

#include "dsp/adau_registers.hpp"
#include "dsp/boot_instant.hpp"
#include "dsp/spdif_probe.hpp"
#include "dsp/u14_ports.hpp"

namespace dsp {

/// Takes the check left in the slot and answers it in the same step.
// uses-cert: stamp GOLD A245-1EEE-75F2-5F8C
class SpdifProbeJob final : public IDspJob {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 1319-4ED2-3651-6FBE
    SpdifProbeJob(SpdifSlot& slot, const AdauRegisters& registers) noexcept
        : slot_(slot), registers_(registers) {}

    /// Serves a waiting check.
    void step(BootInstant now) override;

private:
    [[nodiscard]] SpdifAnswer check() const;

    SpdifSlot& slot_;
    const AdauRegisters& registers_;
};

}  // namespace dsp
