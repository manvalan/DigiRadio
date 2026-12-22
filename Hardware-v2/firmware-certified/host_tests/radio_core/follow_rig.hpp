// uses-cert: stamp-file GOLD 358C-8657-A3F9-DC61
/// @file
/// The follow desk over a chip with programmable bands.
#pragma once

#include "fake_air.hpp"
#include "follow_test_constants.hpp"
#include "radio/follow_desk.hpp"
#include "scan_rig.hpp"

namespace radio_test {

/// Both bands of the air, the hardware and the desks over them.
// uses-cert: stamp GOLD CA1F-CF29-7ADD-2AAE
struct FollowRig {
    // uses-cert: stamp GOLD 1175-1BD3-BE0B-6913
    FollowRig()
    {
        base().chip.replies().air().fm = &fm;
        base().chip.replies().air().dab = &dab;
    }

    /// The service rig below.
    // uses-cert: stamp GOLD 34F5-4589-37C6-7688
    [[nodiscard]] ServiceRig& base() { return scan.base; }

    /// The FM band.
    FakeBand fm;
    /// The DAB band.
    FakeDabBand dab;
    /// Hardware.
    ScanRig scan;
    /// Tuning of a calibration.
    radio::RadioDesk tuning{scan.hardware, scan.base.wires.delay};
    /// The unit following uses.
    radio::FollowDesk desk{tuning, scan.hardware, scan.base.wires.delay};
};

}  // namespace radio_test
