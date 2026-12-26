// uses-cert: stamp-file GOLD 8EAF-BB38-BB7B-4E62
/// @file
/// The strips of the mixer as part of the DSP start-up.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/output_strip_writer.hpp"
#include "dsp/program_setup.hpp"
#include "dsp/toslink_power.hpp"

namespace dsp {

/// The first setup of a downloaded program: the strip cells the image does
/// not ship as wanted, then the optical transmitter off, then what follows.
// uses-cert: stamp GOLD 8314-1CA9-7B47-969F
class StripStartSetup final : public IProgramSetup {
public:
    /// All must outlive this object.
    // uses-cert: stamp GOLD B01E-5980-D669-F08A
    StripStartSetup(IProgramSetup& next, mixer::OutputStripWriter& outputs,
                    mixer::ToslinkPower& toslink) noexcept
        : next_(next), outputs_(outputs), toslink_(toslink) {}

    /// A strip that cannot be written fails the start-up. The optical output
    /// that does not confirm does not: the radio starts, and ToslinkPower
    /// keeps its state Unknown.
    [[nodiscard]] std::expected<void, DspError> apply() override;

private:
    IProgramSetup& next_;
    mixer::OutputStripWriter& outputs_;
    mixer::ToslinkPower& toslink_;
};

}  // namespace dsp
