// uses-cert: stamp-file GOLD 6CD6-7B10-2590-1195
/// @file
/// A RadioService over a programmed band, and the turns of a scan.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>

#include "fake_band.hpp"
#include "radio/dab_constants.hpp"
#include "radio/scan_types.hpp"
#include "service_rig.hpp"

namespace radio_test {

/// Whether AUDIO_MUTE was set, then cleared, after the first writes.
// uses-cert: stamp GOLD F0E3-F4FC-469E-92B5
inline bool mutedThenUnmuted(const FakeBand& band, std::size_t atBoot)
{
    const auto& written = band.mutes();
    return written.size() >= atBoot + 2 &&
           std::ranges::equal(std::span(written).last(2), kMutedThenUnmuted);
}

/// Whether AUDIO_MUTE was set after the first writes and is clear at the
/// end: a scan that ends on the other band is unmuted by its boot too.
// uses-cert: stamp GOLD B3E0-CE45-A44F-8693
inline bool silencedThenSounding(const FakeBand& band, std::size_t atBoot)
{
    const auto& written = band.mutes();
    const auto after = std::span(written).subspan(atBoot);
    return std::ranges::contains(after, kMutedThenUnmuted.front()) &&
           !after.empty() && after.back() == kMutedThenUnmuted.back();
}

/// The writes of AUDIO_MUTE that silence the chip, after the first writes.
// uses-cert: stamp GOLD 0F9D-BDA7-9B93-F663
inline std::size_t mutingsSince(const FakeBand& band, std::size_t atBoot)
{
    const auto after = std::span(band.mutes()).subspan(atBoot);
    return static_cast<std::size_t>(
        std::ranges::count(after, kMutedThenUnmuted.front()));
}

/// The frequency plans of DAB (DAB_SET_FREQ_LIST) the chip was sent.
// uses-cert: stamp GOLD 2D8A-EE2D-5868-068F
inline std::size_t plansSent(const ServiceRig& rig)
{
    return static_cast<std::size_t>(
        std::ranges::count(rig.opcodes(), radio::kOpDabSetFreqList));
}

/// The service with its chip on the fake band.
// uses-cert: stamp GOLD 0D1E-5BFF-B581-57AC
struct ScanServiceRig {
    /// A rig whose tunes and seeks see the band, over this store.
    // uses-cert: stamp GOLD 2361-65B5-BAEA-0A0B
    explicit ScanServiceRig(StoreSetup setup = StoreSetup::Good)
        : base(setup)
    {
        base.chip.replies().air().fm = &band;
        base.chip.replies().air().rds = &names;
        base.chip.replies().air().faults = &faults;
    }

    /// Fakes and service.
    ServiceRig base;
    /// Stations on the air.
    FakeBand band;
    /// The names they send.
    FakeBandRds names;
    /// The commands the chip refuses.
    FakeBandFaults faults;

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

    /// The FM stations of the list.
    // uses-cert: stamp GOLD 9D50-1EC5-E040-D409
    [[nodiscard]] std::size_t listed() const
    {
        std::array<std::optional<radio::FoundFm>, radio::kScanFmCapacity>
            out{};
        return base.seams.scans.box.copyFm(0, out);
    }

    /// The frequency of a listed station, in kHz.
    // uses-cert: stamp GOLD 270A-428C-1C15-E0AD
    [[nodiscard]] std::int32_t khzAt(std::size_t place) const
    {
        return station(place)->frequency.frequency().value();
    }

    /// The name of a listed station.
    // uses-cert: stamp GOLD FB17-30A7-7FFF-1DB8
    [[nodiscard]] std::string nameAt(std::size_t place) const
    {
        const radio::FoundFm found = *station(place);
        return std::string(found.name.text());
    }
};

}  // namespace radio_test
