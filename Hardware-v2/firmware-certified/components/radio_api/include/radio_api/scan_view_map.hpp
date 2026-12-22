// uses-cert: stamp-file GOLD 4C37-D906-3E68-B22B
/// @file
/// The scan data as the HTTP ports answer it.
#pragma once

#include <vector>

#include "api/scan_views.hpp"
#include "radio/scan_ports.hpp"

namespace radio_api {

/// Every FM station published.
[[nodiscard]] std::vector<api::FmStationView> fmViewsOf(
    const radio::IScanSource& source);

/// Every DAB service published.
[[nodiscard]] std::vector<api::DabStationView> dabViewsOf(
    const radio::IScanSource& source);

/// The spectrum of the last report; Idle and empty when the last operation
/// was not one.
[[nodiscard]] api::SpectrumView spectrumViewOf(
    const radio::IScanSource& source);

/// What a Find that ended says.
[[nodiscard]] api::SearchView searchViewOf(const radio::IScanSource& source,
                                           const radio::ScanReport& report);

}  // namespace radio_api
