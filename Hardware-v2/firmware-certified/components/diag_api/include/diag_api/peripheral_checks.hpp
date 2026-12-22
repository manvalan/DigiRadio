// uses-cert: stamp-file GOLD E6EE-EE1C-1E2F-30F7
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
/// Only after a refused registration, one more follows: "registry",
/// MeasuredFailed, "registry_error".
[[nodiscard]] std::vector<api::DiagCheck> peripheralChecks(
    const DiagRegistry& registry);

}  // namespace diag
