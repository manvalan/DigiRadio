// uses-cert: stamp-file GOLD 7A0A-3F45-1452-A494
/// @file
/// Seam over the ESP-IDF calls of the non-blocking scan.
#pragma once

#include <cstdint>
#include <expected>

#include "core/quantity.hpp"
#include "setup_ap/scan_driver.hpp"

namespace setup_ap_shell {

/// Where the last scan started stands.
enum class ScanProgress : std::uint8_t {
    /// The radio is still listening.
    Running,
    /// The records are ready.
    Done,
    /// The radio gave the scan up.
    Failed
};

/// The scan side of the Wi-Fi driver; the decisions live in the class that
/// uses it.
// uses-cert: stamp GOLD 8184-BE36-2C5E-ED5C
class IEspScanApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspScanApi() = default;

    /// Starts a scan of every channel and returns at once.
    [[nodiscard]] virtual std::expected<void, setup_ap::ScanError>
    start() = 0;

    /// Where the scan stands.
    [[nodiscard]] virtual ScanProgress progress() const = 0;

    /// Lets the radio listen for one step.
    virtual void pause(core::Delay<core::ms> step) = 0;

    /// Gives the scan up and frees what it has found.
    virtual void stop() = 0;

    /// The records of a scan that is done; the driver forgets them.
    [[nodiscard]] virtual setup_ap::ScanRecords records() = 0;
};

}  // namespace setup_ap_shell
