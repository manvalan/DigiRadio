// uses-cert: stamp-file GOLD 3AB5-4ADF-E6AA-E2C0
/// @file
/// Composition of the system routes of the API: the version, the Wi-Fi
/// provisioning and scan, the legacy path of the safe image and the pages.
#pragma once

#include "api/command_gate.hpp"
#include "api/legacy_recovery_answer.hpp"
#include "api/version_endpoint.hpp"
#include "boot_shell/scan_done_listener.hpp"
#include "api/wifi_endpoints.hpp"
#include "boot/wifi_credential_sink.hpp"
#include "boot/mirror_status_cell.hpp"
#include "boot_shell/idf_mac_api.hpp"
#include "boot_shell/idf_release_api.hpp"
#include "boot_shell/idf_running_image.hpp"
#include "boot_shell/idf_safe_ap_name.hpp"
#include "boot_shell/wifi_station_address.hpp"
#include "composition/safe_network_status_adapter.hpp"
#include "confirmation_wiring.hpp"
#include "net_shell/idf_board_page.hpp"
#include "net_shell/switched_page.hpp"
#include "setup_ap/wifi_scan_adapter.hpp"
#include "setup_ap/wifi_setup_adapter.hpp"
#include "setup_ap_shell/idf_scan_api.hpp"
#include "setup_ap_shell/page_ap_state.hpp"
#include "setup_ap_shell/radio_scanner.hpp"

namespace firmware {

struct ServicesParts;

/// What the system routes take of the start; all outlive the API.
// uses-cert: stamp GOLD 6689-A3F1-AED3-7F03
struct SystemSources {
    /// Digest, trial and site answer of the running image.
    const Confirmation& confirmation;
    /// Where new credentials go: saved, then announced to the Wi-Fi task.
    boot::IWifiCredentialSink& sink;
    /// Whether a firmware update is being received.
    const boot::IOtaState& update;
    /// The recovery of the boot path.
    boot::IEndpoint& recovery;
    /// State of the setup access point, published by the Wi-Fi task.
    const setup_ap::ApStateCell& apState;
    /// The radio scan, shared with the roaming.
    boot_shell::SharedScan& sharedScan;
    /// State of the copy of the network, published by the Wi-Fi task.
    const boot::MirrorStatusCell& safeCopy;
};

/// What the version route reads of the board.
// uses-cert: stamp GOLD 9120-8AB7-83E9-AECC
struct VersionSources {
    /// Reads through the seams of the start.
    VersionSources(const ServicesParts& parts, const SystemSources& start);

    /// App descriptor of the running image.
    boot_shell::IdfReleaseApi release;
    /// The running image.
    boot_shell::IdfRunningImage image;
    /// Address of the station.
    boot_shell::WifiStationAddress station;
    /// MAC addresses of the chip.
    boot_shell::IdfMacApi mac;
    /// Name of the access point of the safe image.
    boot_shell::IdfSafeApName safeAp{mac};
    /// Whether the safe image holds the home network.
    composition::SafeNetworkStatusAdapter safeNetwork;
    /// The route groups the image composes.
    api::ComposedFeatures features;
};

/// GET /api/system/version and what it reads.
// uses-cert: stamp GOLD 7457-D21C-5D5E-BC5D
struct VersionRoute {
    /// Builds the sources and the route over the gate.
    VersionRoute(const ServicesParts& parts, const SystemSources& start,
                 const api::ICommandGate& gate);

    /// What the route reads.
    VersionSources sources;
    /// The route.
    api::VersionEndpoint endpoint;
};

/// The Wi-Fi routes: provisioning, reset and the long scan.
// uses-cert: stamp GOLD D472-6A13-7ED6-2095
struct WifiRoutes {
    /// Builds the routes over the production sink and the update state.
    WifiRoutes(const SystemSources& start, const api::ICommandGate& gate);

    /// Saves the credentials; never erases them.
    setup_ap::WifiSetupAdapter setup;
    /// POST /api/wifi.
    api::WifiProvisionEndpoint provision;
    /// POST /api/wifi/reset.
    api::WifiResetEndpoint reset;
    /// The radio as the scan sees it.
    setup_ap_shell::IdfScanApi radio;
    /// The scan, one at a time and bounded in time.
    setup_ap_shell::RadioScanner scanner;
    /// The ranked list of networks.
    setup_ap::WifiScanAdapter networks;
    /// POST /api/wifi/scan, completed by the long worker.
    api::WifiScanEndpoint scan;
};

/// The pages of the radio.
// uses-cert: stamp GOLD 955C-0855-21FA-1155
struct PageRoutes {
    /// The root page follows the state published in the cell.
    explicit PageRoutes(const setup_ap::ApStateCell& apState) noexcept;

    /// The board page.
    net_shell::FixedPage board{net_shell::boardPage()};
    /// GET /update.
    net_shell::FixedPage update{net_shell::updatePage()};
    /// GET /setup.
    net_shell::FixedPage setup{net_shell::setupPage()};
    /// The state of the access point as the pages see it.
    setup_ap_shell::PageApState ap;
    /// GET /: the setup page while the access point is on.
    net_shell::SwitchedPage root{board, setup, ap};
};

/// The system routes of the API.
// uses-cert: stamp GOLD 1990-9996-1737-B85B
struct SystemRoutes {
    /// Builds the routes over what they take of the start.
    SystemRoutes(const ServicesParts& parts, const SystemSources& start,
                 const api::ICommandGate& gate);

    /// GET /api/system/version.
    VersionRoute version;
    /// The Wi-Fi routes.
    WifiRoutes wifi;
    /// POST /api/system/safe, over the recovery of the boot path.
    api::LegacyRecoveryAnswer safe;
    /// GET /, /update and /setup.
    PageRoutes pages;
};

}  // namespace firmware
