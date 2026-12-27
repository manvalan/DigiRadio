// uses-cert: stamp-file GOLD 39E2-C7EE-9F7A-137A
/// @file
/// Bands of the scan tests in which the chip refuses some commands.
#pragma once

#include <cstddef>
#include <cstdint>

#include "scan_service_rig.hpp"

namespace radio_test {

/// A full FM scan.
constexpr radio::ScanRequest kFullFmScan{.kind = radio::ScanKind::Full};

/// Low, middle and high station; the upper two send a name.
// uses-cert: stamp GOLD E2CD-C312-9C7E-9DB6
inline void airThreeNamed(ScanServiceRig& rig)
{
    rig.band.air(kLowStation);
    rig.band.air(kMidStation);
    rig.band.air(kHighStation);
    rig.names.tell(kMidStation, kMidName);
    rig.names.tell(kHighStation, kHighName);
}

/// Stations from kLowStation up, kApartUnits apart, whose first look
/// (FM_RSQ_STATUS) the chip refuses.
// uses-cert: stamp GOLD 1A4D-7C07-AD9C-D60B
inline void airRefusingLooks(ScanServiceRig& rig, std::size_t count)
{
    for (std::size_t i = 0; i < count; ++i) {
        const auto units =
            static_cast<std::uint16_t>(kLowStation + i * kApartUnits);
        rig.band.air(units);
        rig.faults.refuseOnce(kBandRsqOp, units);
    }
}

/// Scans the whole FM band to the end of the operation.
// uses-cert: stamp GOLD EAEA-F0F4-BC69-15E7
inline void scanWholeFm(ScanServiceRig& rig)
{
    ASSERT_TRUE(rig.start(kFullFmScan));
    rig.runToEnd();
}

}  // namespace radio_test
