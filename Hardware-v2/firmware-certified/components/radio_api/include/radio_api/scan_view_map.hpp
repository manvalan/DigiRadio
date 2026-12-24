// uses-cert: stamp-file GOLD 159C-9D5C-76FA-48E7
/// @file
/// The scan data as the HTTP ports answer it.
#pragma once

#include <vector>

#include "api/scan_views.hpp"
#include "api/spectrum_views.hpp"
#include "radio/scan_ports.hpp"

namespace radio_api {

/// Every FM station published.
[[nodiscard]] std::vector<api::FmStationHit> fmHitsOf(
    const radio::IScanSource& source);

/// Every DAB service published.
[[nodiscard]] std::vector<api::DabStationHit> dabHitsOf(
    const radio::IScanSource& source);

/// The spectrum of the last report; Idle and empty when the last operation
/// was not one.
[[nodiscard]] api::SpectrumView spectrumViewOf(
    const radio::IScanSource& source);

/// What a Find that ended says.
[[nodiscard]] api::ScanOutcome outcomeOf(const radio::IScanSource& source,
                                         const radio::ScanReport& report);

}  // namespace radio_api
