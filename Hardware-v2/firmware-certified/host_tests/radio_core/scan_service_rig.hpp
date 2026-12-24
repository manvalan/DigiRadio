// uses-cert: stamp-file GOLD 2314-CDA2-63D1-C74E
/// @file
/// A RadioService over a programmed band, and the turns of a scan.
#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "fake_band.hpp"
#include "radio/scan_types.hpp"
#include "service_rig.hpp"

namespace radio_test {

/// The service with its chip on the fake band.
// uses-cert: stamp GOLD EF03-65DB-65E0-5B25
struct ScanServiceRig {
    /// A rig whose tunes and seeks see the band.
    // uses-cert: stamp GOLD 9648-C31F-4AB0-7301
    ScanServiceRig()
    {
        base.chip.replies().air().fm = &band;
        base.chip.replies().air().rds = &names;
    }

    /// Fakes and service.
    ServiceRig base;
    /// Stations on the air.
    FakeBand band;
    /// The names they send.
    FakeBandRds names;

    /// Hands a command to the service.
    // uses-cert: stamp GOLD 45F8-C5D4-050E-FE08
    radio::CommandStatus give(const radio::RadioCommand& command)
    {
        return base.service.handle(command);
    }

    /// Starts an operation with time enough, unless the request says.
    // uses-cert: stamp GOLD 98F9-DDE1-6148-6980
    radio::RadioStatus start(radio::ScanRequest request)
    {
        if (request.budget.value() == 0) {
            request.budget = kAmpleBudget;
        }
        return give(radio::command::StartScan{request}).outcome;
    }

    /// Gives turns until the operation ends; the turns it took.
    // uses-cert: stamp GOLD A9D0-03D2-F6A7-41AA
    std::size_t runToEnd()
    {
        std::size_t turns = 0;
        while (base.service.scanActivity() == radio::ScanActivity::Running &&
               turns < kMostTurns) {
            static_cast<void>(give(radio::command::AdvanceScan{}));
            ++turns;
        }
        return turns;
    }

    /// The published report.
    // uses-cert: stamp GOLD 37C1-C781-FC9A-7CB1
    [[nodiscard]] radio::ScanReport report() const
    {
        return base.seams.scans.box.report();
    }

    /// The FM station at a place of the list.
    // uses-cert: stamp GOLD 3F9A-EC02-9A5D-3D5E
    [[nodiscard]] std::optional<radio::FoundFm> station(
        std::size_t place) const
    {
        std::array<std::optional<radio::FoundFm>, 1> found{};
        static_cast<void>(base.seams.scans.box.copyFm(place, found));
        return found.front();
    }
};

}  // namespace radio_test
