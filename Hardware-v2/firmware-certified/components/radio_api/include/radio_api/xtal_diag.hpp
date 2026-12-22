// uses-cert: stamp-file GOLD 361A-3563-0452-00D0
/// @file
/// The diagnostic check of the crystal calibration.
#pragma once

#include "api/diag_views.hpp"
#include "radio/crystal_resolver.hpp"

namespace radio_api {

/// The "xtal" check: frequency in use, origin and records, failed when a
/// record is corrupt or unreadable. The detail has at most 47 characters.
/// Pure: the source of the diagnostics lists it.
[[nodiscard]] api::DiagCheck xtalDiagCheck(
    const radio::ResolvedCrystal& crystal);

}  // namespace radio_api
