// uses-cert: stamp-file GOLD 887D-C70B-3428-8F35
/// @file
/// The long work of a DSP task that has none.
#pragma once

#include "dsp/u14_ports.hpp"

namespace dsp_shell {

/// For a composition without the U14 check: the chip is never borrowed.
// uses-cert: stamp GOLD 60A4-F293-226B-3198
class IdleDspJob final : public dsp::IDspJob {
public:
    /// Nothing to do.
    // uses-cert: stamp GOLD A4A2-0BDF-B85B-ED49
    void step(dsp::BootInstant /*now*/) override {}
};

}  // namespace dsp_shell
