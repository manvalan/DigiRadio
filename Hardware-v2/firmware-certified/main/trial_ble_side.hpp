// uses-cert: stamp-file GOLD 9ACF-AFFE-ECA8-BAD4
/// @file
/// The BLE switch of the trial image (DIGIRADIO_TRIAL_BLE): the switch, the
/// store the BLE service reads, the route and the listener that serves it.
/// Included and built only in the trial image.
#pragma once

#include "ble_maint/ble_trial_endpoint.hpp"
#include "ble_maint/ble_trial_switch.hpp"
#include "ble_maint/ephemeral_record.hpp"
#include "ble_maint/trial_password_store.hpp"
#include "boot/http_listener.hpp"
#include "boot_shell/esp_http_api.hpp"
#include "boot_shell/trial_route_listener.hpp"
#include "core/monotonic_clock.hpp"

namespace firmware {

struct Maintenance;

/// What the trial side is built over, passed as one object.
// uses-cert: stamp GOLD 16AF-1986-34B0-42FD
struct TrialBleParts {
    /// Password store, crypto and BLE state of the maintenance.
    Maintenance& maintenance;
    /// Monotonic clock of the board.
    const core::IMonotonicClock& clock;
    /// The HTTP seam of the boot server.
    boot_shell::IEspHttpApi& http;
    /// The boot server, started before the trial route.
    boot::IHttpListener& server;
};

/// The trial pieces, built with the web side so that the boot start
/// serves the route; the BLE service reads the store.
// uses-cert: stamp GOLD A9E1-1B78-5570-A56D
struct TrialBleSide {
    /// Builds the pieces over the parts; starts nothing.
    explicit TrialBleSide(const TrialBleParts& parts);

    /// Normal at every boot.
    ble_maint::BleTrialSwitch trial;
    /// The record of a random password, built by the route for On.
    ble_maint::EphemeralRecord ephemeral;
    /// What the BLE service reads instead of the real store.
    ble_maint::TrialPasswordStore store;
    /// GET and PUT /api/trial/ble-maint.
    ble_maint::BleTrialEndpoint endpoint;
    /// The boot server, then the trial route.
    boot_shell::TrialRouteListener listener;
};

}  // namespace firmware
