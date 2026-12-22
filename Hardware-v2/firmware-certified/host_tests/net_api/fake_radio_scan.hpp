// uses-cert: stamp-file GOLD AEE8-0910-156C-E7E8
/// @file
/// Fake of the scan port of the radio.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "api/radio_scan.hpp"

namespace api_test {

/// What the scans were asked.
// uses-cert: stamp GOLD EE70-3061-C306-561B
struct ScanCalls {
    /// Every station search asked.
    std::vector<api::ScanRequest> searches;
    /// Every band asked for a band scan.
    std::vector<api::TunerBand> bands;
    /// Deadline of every call.
    std::vector<core::Delay<core::ms>> deadlines;
};

/// Scans that record what they were asked and answer what the test chose.
// uses-cert: stamp GOLD 62D4-758C-7C37-1B52
class FakeRadioScan final : public api::IRadioScan {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// Outcome of a station search.
    api::ScanOutcome outcome;
    /// Result of a band scan.
    api::BandScanView found;
    /// The calls received.
    ScanCalls calls;

    /// Records the search.
    [[nodiscard]] std::expected<api::ScanOutcome, api::PortFailure>
    // uses-cert: stamp GOLD 0CD8-7626-D16B-5E4E
    scanStation(const api::ScanRequest& request,
                core::Delay<core::ms> within) override
    {
        calls.searches.push_back(request);
        calls.deadlines.push_back(within);
        if (failure) {
            return std::unexpected(*failure);
        }
        return outcome;
    }

    /// Records the band.
    // uses-cert: stamp GOLD E1F0-AEFF-4F3B-A58D
    [[nodiscard]] std::expected<api::BandScanView, api::PortFailure> scanBand(
        api::TunerBand band, core::Delay<core::ms> within) override
    {
        calls.bands.push_back(band);
        calls.deadlines.push_back(within);
        if (failure) {
            return std::unexpected(*failure);
        }
        return found;
    }
};

}  // namespace api_test
