// uses-cert: stamp-file GOLD 33DE-FD76-5330-DE25
/// @file
/// Ports around the U14 operation: who else may hold the DSP, and how the
/// DSP task carries a long job.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/boot_instant.hpp"
#include "dsp/bridge_types.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/u14_types.hpp"

namespace dsp {

/// The state of the SigmaStudio bridge.
// uses-cert: stamp GOLD E617-ECC8-1D03-4BE8
class IBridgeActivity {
public:
    /// Lets the concrete source release its resources.
    virtual ~IBridgeActivity() = default;

    /// Not Closed while the bridge may drive the chip. A query only.
    [[nodiscard]] virtual BridgeState state() const = 0;
};

/// Tells others that U14 and the DSP are taken: they must keep off.
// uses-cert: stamp GOLD 1D2E-1E10-62DA-A7CE
class IU14Activity {
public:
    /// Lets the concrete source release its resources.
    virtual ~IU14Activity() = default;

    /// Not Idle from the accepted request to the end. A query only.
    [[nodiscard]] virtual U14Activity activity() const = 0;
};

/// Lending the chip for another program.
// uses-cert: stamp GOLD DD5A-6964-86E6-0914
class IDspMaintenance {
public:
    /// Lets the concrete lender release its resources.
    virtual ~IDspMaintenance() = default;

    /// Takes the chip from the audio program; NotPowered without supply.
    [[nodiscard]] virtual std::expected<void, DspError>
    beginMaintenance() = 0;

    /// Gives it back: the program is downloaded again.
    virtual void endMaintenance() = 0;
};

/// Long work the DSP task carries out, one short step each period.
// uses-cert: stamp GOLD 289F-3344-BA8A-2DC6
class IDspJob {
public:
    /// Lets the concrete job release its resources.
    virtual ~IDspJob() = default;

    /// One step; nothing when there is nothing to do.
    virtual void step(BootInstant now) = 0;
};

}  // namespace dsp
