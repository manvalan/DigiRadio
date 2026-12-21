// uses-cert: stamp-file GOLD 5AD5-2BDC-DC17-9AFF
/// @file
/// The peripheral checks as GET /api/diag reports them.
///
/// This is not a whole api::IDiagSource: the firmware and system figures of
/// api::DiagReport belong to other parts. Integration builds the source and
/// appends these checks to DiagReport::checks.
#pragma once

#include <vector>

#include "api/diag_views.hpp"
#include "diag/diag_registry.hpp"

namespace diag {

/// One api::DiagCheck for each expected peripheral, in the order of
/// kExpectedChecks. A check that did not run is NotRun, never MeasuredOk.
[[nodiscard]] std::vector<api::DiagCheck> peripheralChecks(
    const DiagRegistry& registry);

}  // namespace diag
