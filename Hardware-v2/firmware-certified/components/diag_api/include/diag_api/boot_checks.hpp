// uses-cert: stamp-file GOLD DCFF-0788-9009-EFE2
/// @file
/// The checks of the boot self-test as GET /api/diag reports them.
#pragma once

#include <vector>

#include "api/diag_views.hpp"
#include "boot/self_test_report.hpp"

namespace diag {

/// One api::DiagCheck for each check of chapter 1, in the order of
/// boot::CheckId. CheckId::Peripherals is left out, because the peripheral
/// checks are reported one by one. A check that did not run is NotRun.
[[nodiscard]] std::vector<api::DiagCheck> bootChecks(
    const boot::SelfTestReport& report);

}  // namespace diag
