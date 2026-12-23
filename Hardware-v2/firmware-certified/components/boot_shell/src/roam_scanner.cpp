// uses-cert: stamp-file GOLD 23F3-79B9-1D89-B00E
/// @file
/// Turn, start and bounded wait of the scan of the roaming.

#include "boot_shell/roam_scanner.hpp"

#include <expected>

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 9DEA-4D17-F890-F3DE
RoamScanner::RoamScanner(IEspRoamScanApi& api,
                         std::binary_semaphore& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD 2CF2-0CEC-E65F-CEAE
EspResult<std::vector<boot::ApCandidate>> RoamScanner::scan(
    core::Delay<core::ms> limit)
{
    if (!turn_.try_acquire()) {
        return std::unexpected(kEspErrWifiState);
    }
    auto nodes = scanInTurn(limit);
    turn_.release();
    return nodes;
}

// uses-cert: stamp GOLD C774-90AA-E304-0B96
EspResult<std::vector<boot::ApCandidate>> RoamScanner::scanInTurn(
    core::Delay<core::ms> limit)
{
    if (const auto started = api_.start(); !started) {
        return std::unexpected(started.error());
    }
    const ScanProgress end = awaitScan(api_, limit);
    if (end == ScanProgress::Done) {
        return api_.records();
    }
    return std::unexpected(end == ScanProgress::Running ? kEspErrTimeout
                                                        : kEspFail);
}

}  // namespace boot_shell
