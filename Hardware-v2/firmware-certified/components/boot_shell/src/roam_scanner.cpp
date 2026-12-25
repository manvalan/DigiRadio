// uses-cert: stamp-file GOLD 1BDB-F544-0DDC-D3FE
/// @file
/// Turn, start and bounded wait of the scan of the roaming.

#include "boot_shell/roam_scanner.hpp"

#include <expected>

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 224B-BFB0-6A5B-D8B2
RoamScanner::RoamScanner(IEspRoamScanApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD EDE4-86AC-E8AC-FC00
EspResult<std::vector<boot::ApCandidate>> RoamScanner::scan(
    core::Delay<core::ms> limit)
{
    const auto number = turn_.tryTake();
    if (!number) {
        return std::unexpected(kEspErrWifiState);
    }
    auto nodes = finish(*number, api_.start(), limit);
    turn_.release();
    return nodes;
}

// uses-cert: stamp GOLD 8652-9867-F0CA-A2AF
EspResult<std::vector<boot::ApCandidate>> RoamScanner::scanNamed(
    std::string_view ssid, core::Delay<core::ms> limit)
{
    const auto number = turn_.tryTake();
    if (!number) {
        return std::unexpected(kEspErrWifiState);
    }
    auto nodes = finish(*number, api_.startNamed(ssid), limit);
    turn_.release();
    return nodes;
}

// uses-cert: stamp GOLD 41E0-CC3E-6C80-0D63
EspResult<std::vector<boot::ApCandidate>> RoamScanner::finish(
    TurnNumber number, const EspResult<void>& started,
    core::Delay<core::ms> limit)
{
    if (!started) {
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
