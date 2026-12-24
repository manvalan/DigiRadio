// uses-cert: stamp-file GOLD C1B2-0DC5-FEAF-4D70
/// @file
/// The follow desk over a chip with programmable bands.
#pragma once

#include "fake_air.hpp"
#include "follow_test_constants.hpp"
#include "radio/follow_desk.hpp"
#include "scan_rig.hpp"

namespace radio_test {

/// Both bands of the air, the hardware and the desks over them.
// uses-cert: stamp GOLD 77CC-331D-EA96-AB17
struct FollowRig {
    // uses-cert: stamp GOLD B875-A7E2-F4F4-EE72
    FollowRig()
    {
        base().chip.replies().air().fm = &fm;
        base().chip.replies().air().dab = &dab;
    }

    /// The service rig below.
    // uses-cert: stamp GOLD 1181-9589-6D90-D6B7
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
