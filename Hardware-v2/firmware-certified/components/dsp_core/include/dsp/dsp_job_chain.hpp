// uses-cert: stamp-file GOLD 5763-AA6C-0FDF-C41B
/// @file
/// Two long jobs stepped as one by the DSP task.
#pragma once

#include "dsp/boot_instant.hpp"
#include "dsp/u14_ports.hpp"

namespace dsp {

/// Steps one job and then the other; chains nest for more.
// uses-cert: stamp GOLD BA31-22B8-3984-128E
class DspJobChain final : public IDspJob {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 5BE9-BBB0-D64D-EA2C
    DspJobChain(IDspJob& first, IDspJob& second) noexcept
        : first_(first), second_(second) {}

    /// One step of each.
    // uses-cert: stamp GOLD 55B1-4CE6-AB65-AF3C
    void step(BootInstant now) override
    {
        first_.step(now);
        second_.step(now);
    }

private:
    IDspJob& first_;
    IDspJob& second_;
};

}  // namespace dsp
