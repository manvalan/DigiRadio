// uses-cert: stamp-file GOLD 9C62-A7D4-650E-77A1
/// @file
/// BLE transport on protocomm and NimBLE: the secure session, the three
/// command endpoints, and the session events that feed the gate.

#include "ble_shell/idf_ble_transport.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>

#include "esp_event.h"
#include "protocomm_security.h"
#include "protocomm_security2.h"

namespace ble_shell {

namespace {

/// Copies the text into a buffer that protocomm frees, and hands it back.
// uses-cert: stamp GOLD 7F48-E517-D8CA-ABE6
esp_err_t reply(const std::string& text, uint8_t** out, ssize_t* outlen)
{
    auto* buffer = static_cast<uint8_t*>(std::malloc(text.size() + 1));
    if (buffer == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    std::memcpy(buffer, text.data(), text.size());
    *out = buffer;
    *outlen = static_cast<ssize_t>(text.size());
    return ESP_OK;
}

/// The body of a request: the bytes protocomm gave, as text.
// uses-cert: stamp GOLD 0AD4-93B0-006C-2164
std::string_view bodyOf(const uint8_t* in, ssize_t length)
{
    if (in == nullptr || length <= 0) {
        return {};
    }
    return std::string_view(reinterpret_cast<const char*>(in),
                            static_cast<std::size_t>(length));
}

/// Runs the command of the endpoint binding on the body.
// uses-cert: stamp GOLD 840D-D9D2-580F-B876
boot::HttpResponse runBound(void* priv, std::string_view body)
{
    const auto* binding = static_cast<const EndpointBinding*>(priv);
    return binding->router->run(binding->command, body);
}

/// Called by protocomm for a command endpoint, after the secure session.
/// Six parameters: the signature is fixed by protocomm_req_handler_t, and
/// Michele waived CTF-006 for this one function (card of 21/12, 08:05 UTC).
// uses-cert: stamp GOLD FF2A-023B-6D15-0BFD
// uses-cert: ignore[CTF-006] IDF fixes the 6 params of protocomm handlers
esp_err_t runCommand(
    uint32_t, const uint8_t* in, ssize_t inlen, uint8_t** out,
    ssize_t* outlen, void* priv)
{
    const auto answer = runBound(priv, bodyOf(in, inlen));
    return reply(answer.body, out, outlen);
}

/// Called on the event loop when a secure session ends its setup: a wrong
/// password counts as a failure, a good one clears the failures.
// uses-cert: stamp GOLD 2708-FB94-C8AE-A270
void onSessionEvent(void* arg, esp_event_base_t base, int32_t id, void* data)
{
    static_cast<void>(base);
    static_cast<void>(data);
    auto* gate = static_cast<ble_maint::SessionGate*>(arg);
    if (id == PROTOCOMM_SECURITY_SESSION_CREDENTIALS_MISMATCH) {
        gate->failed();
    } else if (id == PROTOCOMM_SECURITY_SESSION_SETUP_OK) {
        gate->succeeded();
    }
}

/// The names and characteristics of the four endpoints.
// uses-cert: stamp GOLD 062D-7CD3-938F-BBBF
std::array<protocomm_ble_name_uuid_t, kBleEndpointCount> endpointNames()
{
    return {{{kSessionEndpoint, kSessionUuid},
             {kStatusEndpoint, kStatusUuid},
             {kWifiSetEndpoint, kWifiSetUuid},
             {kSafeRestartEndpoint, kSafeRestartUuid}}};
}

/// The configuration of the BLE side of protocomm.
// uses-cert: stamp GOLD F291-F9AD-54BF-A374
protocomm_ble_config_t bleConfig(
    std::array<protocomm_ble_name_uuid_t, kBleEndpointCount>& names)
{
    protocomm_ble_config_t config{};
    std::strncpy(config.device_name, kBleDeviceName,
                 sizeof(config.device_name) - 1);
    std::copy(kBleServiceUuid.begin(), kBleServiceUuid.end(),
              config.service_uuid);
    config.nu_lookup_count = static_cast<ssize_t>(names.size());
    config.nu_lookup = names.data();
    return config;
}

}  // namespace

// uses-cert: stamp GOLD 0F4D-E83C-C951-F7F3
IdfBleTransport::IdfBleTransport(ble_maint::BleCommandRouter& router,
                                 ble_maint::SessionGate& gate) noexcept
    : gate_(gate),
      bindings_{{{&router, commands::CommandId::Status},
                 {&router, commands::CommandId::WifiSet},
                 {&router, commands::CommandId::SafeRestart}}},
      names_(endpointNames())
{
}

// uses-cert: stamp GOLD 7BC4-40FD-3285-1960
std::expected<void, ble_maint::TransportError> IdfBleTransport::start(
    const ble_maint::PasswordRecord& record)
{
    stopStack();
    const auto salt = record.salt();
    const auto verifier = record.verifier();
    salt_.assign(salt.begin(), salt.end());
    verifier_.assign(verifier.begin(), verifier.end());
    startStack();
    if (pc_ == nullptr) {
        return std::unexpected(ble_maint::TransportError::StartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 2B75-C65D-D824-22B7
std::expected<void, ble_maint::TransportError> IdfBleTransport::advertise(
    ble_maint::AdvertisingMode mode, core::Delay<core::ms> interval)
{
    static_cast<void>(interval);
    if (mode == ble_maint::AdvertisingMode::Off) {
        stopStack();
        return {};
    }
    if (pc_ == nullptr && !salt_.empty()) {
        startStack();
    }
    if (pc_ == nullptr) {
        return std::unexpected(ble_maint::TransportError::StartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD C36C-751B-E9FD-00FE
void IdfBleTransport::stop()
{
    stopStack();
    salt_.clear();
    verifier_.clear();
}

// uses-cert: stamp GOLD 6FE5-ECD1-E5E7-3B96
void IdfBleTransport::startStack()
{
    pc_ = protocomm_new();
    if (pc_ != nullptr && !configureStack()) {
        stopStack();
    }
}

// uses-cert: stamp GOLD B3EB-BDE4-CF36-9CF8
bool IdfBleTransport::configureStack()
{
    const protocomm_security2_params_t params = {
        reinterpret_cast<const char*>(salt_.data()),
        static_cast<uint16_t>(salt_.size()),
        reinterpret_cast<const char*>(verifier_.data()),
        static_cast<uint16_t>(verifier_.size())};
    protocomm_ble_config_t config = bleConfig(names_);
    return protocomm_ble_start(pc_, &config) == ESP_OK &&
           protocomm_set_security(pc_, kSessionEndpoint, &protocomm_security2,
                                  &params) == ESP_OK &&
           addCommandEndpoints() &&
           esp_event_handler_register(PROTOCOMM_SECURITY_SESSION_EVENT,
                                      ESP_EVENT_ANY_ID, onSessionEvent,
                                      &gate_) == ESP_OK;
}

// uses-cert: stamp GOLD 8A9E-A805-603F-BCE2
bool IdfBleTransport::addCommandEndpoints()
{
    return protocomm_add_endpoint(pc_, kStatusEndpoint, runCommand,
                                  &bindings_[0]) == ESP_OK &&
           protocomm_add_endpoint(pc_, kWifiSetEndpoint, runCommand,
                                  &bindings_[1]) == ESP_OK &&
           protocomm_add_endpoint(pc_, kSafeRestartEndpoint, runCommand,
                                  &bindings_[2]) == ESP_OK;
}

// uses-cert: stamp GOLD E4E2-9FF7-DA6C-0415
void IdfBleTransport::stopStack()
{
    if (pc_ == nullptr) {
        return;
    }
    const esp_err_t unregistered = esp_event_handler_unregister(
        PROTOCOMM_SECURITY_SESSION_EVENT, ESP_EVENT_ANY_ID, onSessionEvent);
    const esp_err_t stopped = protocomm_ble_stop(pc_);
    protocomm_delete(pc_);
    pc_ = nullptr;
    lastStopClean_ = unregistered == ESP_OK && stopped == ESP_OK;
}

// uses-cert: stamp GOLD 5627-A686-90D9-92CC
bool IdfBleTransport::stoppedCleanly() const noexcept
{
    return lastStopClean_;
}

}  // namespace ble_shell
