// uses-cert: stamp-file GOLD 30D5-1EFF-E565-853B
/// @file
/// What the scan tests stand on: a chip behind RadioHardware and the
/// scan data, without a RadioService in the way.
#pragma once


#include "radio/radio_hardware.hpp"
#include "radio/scan_job.hpp"
#include "service_rig.hpp"

namespace radio_test {

/// The collaborators a rig gives to a RadioService or RadioHardware.
// uses-cert: stamp GOLD 3051-511A-2FB3-615B
inline radio::RadioParts partsOf(ServiceRig& base)
{
    const radio::CalibrationParts calibration{
        base.seams.crystal, base.seams.store, base.wires.delay,
        kFallbackResolved};
    const radio::ScanParts scan{base.seams.scans.box, base.bench.time,
                                base.seams.scans.crystal};
    const radio::OperationParts operations{calibration, scan};
    return radio::RadioParts{
        base.loader,        base.wires.transport,    base.wires.stc,
        base.images.chosen, base.wires.gates.window, base.seams.alive,
        operations};
}

/// The hardware of a service rig.
// uses-cert: stamp GOLD BD9C-FD5F-CE69-D89C
struct ScanRig {
    /// Fakes of chip, clock and data.
    ServiceRig base;
    /// Store report of the boot.
    radio::HealthBox health{base.images.chosen.choose()};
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
