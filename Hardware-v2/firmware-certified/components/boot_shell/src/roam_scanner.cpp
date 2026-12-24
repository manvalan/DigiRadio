// uses-cert: stamp-file GOLD 4E98-7487-F3EE-DEE8
/// @file
/// Turn, start and bounded wait of the scan of the roaming.

#include "boot_shell/roam_scanner.hpp"

#include <expected>

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 99BF-FF1E-E91A-DB0B
RoamScanner::RoamScanner(IEspRoamScanApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD 9599-324A-DE00-FE09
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

// uses-cert: stamp GOLD BBEC-31D7-1D7E-AAB9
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
