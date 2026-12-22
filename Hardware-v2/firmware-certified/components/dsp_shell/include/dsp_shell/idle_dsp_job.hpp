// uses-cert: stamp-file GOLD 9628-A76B-3D35-E49D
/// @file
/// The long work of a DSP task that has none.
#pragma once

#include "dsp/u14_ports.hpp"

namespace dsp_shell {

/// For a composition without the U14 check: the chip is never borrowed.
// uses-cert: stamp GOLD 27C2-EB7A-6245-4704
class IdleDspJob final : public dsp::IDspJob {
public:
    /// Nothing to do.
    // uses-cert: stamp GOLD F569-E83C-8A8D-2BEE
    void step(dsp::BootInstant /*now*/) override {}
};

}  // namespace dsp_shell
