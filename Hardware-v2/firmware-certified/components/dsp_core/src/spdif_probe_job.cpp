// uses-cert: stamp-file GOLD 5F74-7669-39B3-D17B
/// @file
/// Reads the S/PDIF transmitter registers for who asks.

#include "dsp/spdif_probe_job.hpp"

#include "dsp/spdif_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD ADFA-244A-3698-9144
void SpdifProbeJob::step(BootInstant /*now*/)
{
    if (const auto next = slot_.take()) {
        slot_.answer(next->ticket, check());
    }
}

/// Every register against its value; a bus error ends the check.
// uses-cert: stamp GOLD C269-D35D-00FA-8B8F
SpdifAnswer SpdifProbeJob::check() const
{
    for (const ExpectedRegister& wanted : kSpdifRegisters) {
        const auto held = registers_.read16(wanted.address);
        if (!held) {
            return std::unexpected(held.error());
        }
        if (*held != wanted.value) {
            return SpdifState::Different;
        }
    }
    return SpdifState::AsProgrammed;
}

}  // namespace dsp
