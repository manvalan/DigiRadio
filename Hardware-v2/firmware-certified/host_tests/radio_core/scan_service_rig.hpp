// uses-cert: stamp-file GOLD 36AF-2E95-2C6E-F727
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
// uses-cert: stamp GOLD 3B2D-E946-9F68-C252
struct ScanServiceRig {
    /// A rig whose tunes and seeks see the band.
    // uses-cert: stamp GOLD 6AC7-653A-F9C3-CDDB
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
    // uses-cert: stamp GOLD D8C6-DCD0-1B84-E6CF
    radio::CommandStatus give(const radio::RadioCommand& command)
    {
        return base.service.handle(command);
    }

    /// Starts an operation with time enough, unless the request says.
    // uses-cert: stamp GOLD 9707-AFF7-5716-448F
    radio::RadioStatus start(radio::ScanRequest request)
    {
        if (request.budget.value() == 0) {
            request.budget = kAmpleBudget;
        }
        return give(radio::command::StartScan{request}).outcome;
    }

    /// Gives turns until the operation ends; the turns it took.
    // uses-cert: stamp GOLD E4C9-01EF-9801-FACD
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
    // uses-cert: stamp GOLD 7F7A-CD9A-54CD-AF8D
    [[nodiscard]] radio::ScanReport report() const
    {
        return base.seams.scans.box.report();
    }

    /// The FM station at a place of the list.
    // uses-cert: stamp GOLD EBB0-30F7-55A6-9D65
    [[nodiscard]] std::optional<radio::FoundFm> station(
        std::size_t place) const
    {
        std::array<std::optional<radio::FoundFm>, 1> found{};
        static_cast<void>(base.seams.scans.box.copyFm(place, found));
        return found.front();
    }
};

}  // namespace radio_test
