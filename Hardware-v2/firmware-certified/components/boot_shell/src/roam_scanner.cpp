// uses-cert: stamp-file GOLD 3562-ACDA-856D-C0C6
/// @file
/// Turn, start and bounded wait of the scan of the roaming.

#include "boot_shell/roam_scanner.hpp"

#include <expected>

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD E374-68B2-C61C-0A32
RoamScanner::RoamScanner(IEspRoamScanApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD E2E2-CF81-F126-3C4D
EspResult<std::vector<boot::ApCandidate>> RoamScanner::scan(
    core::Delay<core::ms> limit)
{
    const auto number = turn_.tryTake();
    if (!number) {
        return std::unexpected(kEspErrWifiState);
    }
    auto nodes = scanInTurn(*number, limit);
    turn_.release();
    return nodes;
}

// uses-cert: stamp GOLD AC3B-5558-3782-317D
EspResult<std::vector<boot::ApCandidate>> RoamScanner::scanInTurn(
    TurnNumber number, core::Delay<core::ms> limit)
{
    if (const auto started = api_.start(); !started) {
        return std::unexpected(started.error());
    }
    const ScanProgress end = awaitScan(api_, turn_, number, limit);
    if (end == ScanProgress::Done) {
        return api_.records();
    }
    return std::unexpected(end == ScanProgress::Running ? kEspErrTimeout
                                                        : kEspFail);
}

}  // namespace boot_shell
