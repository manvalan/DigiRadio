// uses-cert: stamp-file GOLD A085-AD7B-2CBC-2CFD
/// @file
/// Ports around the U14 operation: who else may hold the DSP, and how the
/// DSP task carries a long job.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/boot_instant.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/u14_types.hpp"

namespace dsp {

/// Whether the SigmaStudio bridge is open.
enum class BridgeState : std::uint8_t { Closed, Open };

/// The state of the SigmaStudio bridge.
// uses-cert: stamp GOLD D45A-8C13-5E54-D52E
class IBridgeActivity {
public:
    /// Lets the concrete source release its resources.
    virtual ~IBridgeActivity() = default;

    /// Open while the bridge may drive the chip. A query only.
    [[nodiscard]] virtual BridgeState state() const = 0;
};

/// Tells others that U14 and the DSP are taken: they must keep off.
// uses-cert: stamp GOLD 951A-5B9E-8406-2A0E
class IU14Activity {
public:
    /// Lets the concrete source release its resources.
    virtual ~IU14Activity() = default;

    /// Not Idle from the accepted request to the end. A query only.
    [[nodiscard]] virtual U14Activity activity() const = 0;
};

/// Lending the chip for another program.
// uses-cert: stamp GOLD 8BB7-146F-F2ED-667E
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
// uses-cert: stamp GOLD 8B05-1366-CC76-A166
class IDspJob {
public:
    /// Lets the concrete job release its resources.
    virtual ~IDspJob() = default;

    /// One step; nothing when there is nothing to do.
    virtual void step(BootInstant now) = 0;
};

}  // namespace dsp
