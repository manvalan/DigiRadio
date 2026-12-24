// uses-cert: stamp-file GOLD 00FC-DA65-72E1-601A
/// @file
/// What the scan tests stand on: a chip behind RadioHardware and the
/// scan data, without a RadioService in the way.
#pragma once

#include <array>
#include <cstdint>

#include "radio/radio_hardware.hpp"
#include "radio/scan_job.hpp"
#include "radio/service_constants.hpp"
#include "radio/store_inspector.hpp"
#include "service_rig.hpp"

namespace radio_test {

/// The store of a rig, checked once.
// uses-cert: stamp GOLD 3DA8-6BDE-A558-8D58
inline radio::StoreReport inspected(const radio::IFlashReader& flash)
{
    std::array<std::uint8_t, radio::kStoreScratchBytes> scratch{};
    return radio::inspectStore(flash, scratch);
}

/// The collaborators a rig gives to a RadioService or RadioHardware.
// uses-cert: stamp GOLD 510B-E3DF-31F5-26E3
inline radio::RadioParts partsOf(ServiceRig& base)
{
    const radio::CalibrationParts calibration{
        base.seams.crystal, base.seams.store, base.wires.delay};
    const radio::ScanParts scan{base.seams.scans.box, base.bench.time};
    const radio::OperationParts operations{calibration, scan};
    return radio::RadioParts{
        base.loader,        base.wires.transport,    base.wires.stc,
        base.seams.flash,   base.wires.gates.window, base.seams.alive,
        operations};
}

/// The hardware of a service rig.
// uses-cert: stamp GOLD 8835-35DE-2E17-718F
struct ScanRig {
    /// Fakes of chip, clock and data.
    ServiceRig base;
    /// Store report of the boot.
    radio::HealthBox health{inspected(base.seams.flash)};
    /// Tuners and band.
    radio::RadioHardware hardware{partsOf(base), health};
    /// What the jobs work with.
    radio::ScanContext context{hardware, base.seams.scans.box,
                               base.bench.time, base.wires.delay,
                               base.seams.scans.identity};

    /// The published report.
    // uses-cert: stamp GOLD 5BFE-7AA5-4A42-F5AD
    [[nodiscard]] radio::ScanReport report() const
    {
        return base.seams.scans.box.report();
    }
};

}  // namespace radio_test
