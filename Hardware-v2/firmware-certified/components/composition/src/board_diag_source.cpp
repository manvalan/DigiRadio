// uses-cert: stamp-file GOLD F52E-F1F8-4009-53A5
/// @file
/// What GET /api/diag reports in this image: the identifier, the boot
/// checks and the peripheral checks.

#include "composition/board_diag_source.hpp"

#include <optional>
#include <utility>
#include <vector>

#include "diag_api/boot_checks.hpp"
#include "diag_api/peripheral_checks.hpp"

namespace composition {

std::expected<api::DiagReport, api::PortFailure>
// uses-cert: stamp GOLD 9291-C2C6-8ADD-AF46
BoardDiagSource::diagnostics() const
{
    std::vector<api::DiagCheck> checks =
        diag::bootChecks(sources_.selfTest.report());
    const diag::DiagRegistry* registry = sources_.peripherals.registry();
    if (registry != nullptr) {
        std::vector<api::DiagCheck> peripherals =
            diag::peripheralChecks(*registry);
        checks.insert(checks.end(), peripherals.begin(), peripherals.end());
    }
    return api::DiagReport{.eui64 = sources_.identity.identity().eui64,
                           .firmware = std::nullopt,
                           .system = std::nullopt,
                           .checks = std::move(checks)};
}

}  // namespace composition
