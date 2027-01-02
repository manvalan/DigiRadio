// uses-cert: stamp-file GOLD ED7B-C3A8-6438-58A1
/// @file
/// protocomm and NimBLE behind the seam: the endpoint handler, the session
/// events and the configuration of the BLE side.

#include "ble_shell/idf_protocomm_api.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>

#include "ble_maint/device_name.hpp"
#include "esp_event.h"
#include "esp_mac.h"
#include "host/ble_hs.h"
#include "protocomm_security.h"
#include "protocomm_security2.h"

namespace ble_shell {

namespace {

/// The outcome of an ESP-IDF call, for the seam.
// uses-cert: stamp GOLD 0D53-231C-5A67-62DF
StepResult stepOf(esp_err_t code)
{
    return code == ESP_OK ? StepResult::Done : StepResult::Refused;
}

/// Copies the text into a buffer that protocomm frees, and hands it back.
// uses-cert: stamp GOLD 3ED9-81AA-B040-9C81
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
// uses-cert: stamp GOLD A25A-25D2-D1D2-731E
std::string_view bodyOf(const uint8_t* in, ssize_t length)
{
    if (in == nullptr || length <= 0) {
        return {};
    }
    return std::string_view(reinterpret_cast<const char*>(in),
                            static_cast<std::size_t>(length));
}

/// Runs the command of the endpoint binding on the body.
// uses-cert: stamp GOLD 3C60-3D8E-8C94-81FD
boot::HttpResponse runBound(void* priv, std::string_view body)
{
    const auto* binding = static_cast<const EndpointBinding*>(priv);
    return binding->router->run(binding->command, body);
}

/// Called by protocomm for a command endpoint, after the secure session.
/// Six parameters: the signature is fixed by protocomm_req_handler_t.
// uses-cert: stamp GOLD AB53-DE28-DD6C-32C0
// uses-cert: external-signature[protocomm_req_handler_t] ESP-IDF 6.1
esp_err_t runCommand(
    uint32_t, const uint8_t* in, ssize_t inlen, uint8_t** out,
    ssize_t* outlen, void* priv)
{
    const auto answer = runBound(priv, bodyOf(in, inlen));
    return reply(answer.body, out, outlen);
}

/// Called on the event loop when a secure session ends its setup: a wrong
/// password counts as a failure, a good one clears the failures and starts
/// the session. A connection that begins or ends has no session yet.
// uses-cert: stamp GOLD 030B-9DD6-26CA-5D85
void onSessionEvent(void* arg, esp_event_base_t base, int32_t id, void* data)
{
    static_cast<void>(data);
    auto* gate = static_cast<ble_maint::SessionGate*>(arg);
    if (base == PROTOCOMM_TRANSPORT_BLE_EVENT) {
        gate->connectionChanged();
    } else if (id == PROTOCOMM_SECURITY_SESSION_CREDENTIALS_MISMATCH) {
        gate->failed();
    } else if (id == PROTOCOMM_SECURITY_SESSION_SETUP_OK) {
        gate->succeeded();
    }
}

/// The names and characteristics of the endpoints, in the IDF type.
// uses-cert: stamp GOLD 8D6B-15D6-C20E-A6E1
std::array<protocomm_ble_name_uuid_t, kBleEndpointCount> endpointNames()
{
    std::array<protocomm_ble_name_uuid_t, kBleEndpointCount> names{};
    std::ranges::transform(
        kBleEndpoints, names.begin(), [](const BleEndpoint& endpoint) {
            return protocomm_ble_name_uuid_t{endpoint.name, endpoint.uuid};
        });
    return names;
}

/// The name of this board, from its Bluetooth address. An address that
/// cannot be read stays at zero: the board is still found.
// uses-cert: stamp GOLD A554-4713-096C-5189
std::string boardDeviceName()
{
    ble_maint::BoardMac mac{};
    static_cast<void>(esp_read_mac(mac.data(), ESP_MAC_BT));
    return ble_maint::deviceName(mac);
}

/// The configuration of the BLE side of protocomm.
// uses-cert: stamp GOLD 644F-B68D-7DD2-7A0A
protocomm_ble_config_t bleConfig(
    std::array<protocomm_ble_name_uuid_t, kBleEndpointCount>& names)
{
    protocomm_ble_config_t config{};
    std::strncpy(config.device_name, boardDeviceName().c_str(),
                 sizeof(config.device_name) - 1);
    std::copy(kBleServiceUuid.begin(), kBleServiceUuid.end(),
              config.service_uuid);
    config.nu_lookup_count = static_cast<ssize_t>(names.size());
    config.nu_lookup = names.data();
    return config;
}

}  // namespace

// uses-cert: stamp GOLD F4D5-87F1-4665-3116
IdfProtocommApi::IdfProtocommApi() noexcept : names_(endpointNames()) {}

// uses-cert: stamp GOLD 52D7-F901-E7F5-9319
void IdfProtocommApi::create()
{
    pc_ = protocomm_new();
}

// uses-cert: stamp GOLD 343C-DD35-7CF3-7670
bool IdfProtocommApi::created() const
{
    return pc_ != nullptr;
}

// uses-cert: stamp GOLD 6BF7-48FC-1196-45FC
StepResult IdfProtocommApi::startBle()
{
    protocomm_ble_config_t config = bleConfig(names_);
    return stepOf(protocomm_ble_start(pc_, &config));
}

// uses-cert: stamp GOLD 8611-46ED-B6E6-13F2
StepResult IdfProtocommApi::setVersion()
{
    return stepOf(
        protocomm_set_version(pc_, kProtoVersionEndpoint, kProtoVersion));
}

// uses-cert: stamp GOLD 01A3-A894-C740-5BA2
StepResult IdfProtocommApi::setSecurity(const SrpKeys& keys)
{
    const protocomm_security2_params_t params = {
        reinterpret_cast<const char*>(keys.salt.data()),
        static_cast<uint16_t>(keys.salt.size()),
        reinterpret_cast<const char*>(keys.verifier.data()),
        static_cast<uint16_t>(keys.verifier.size())};
    return stepOf(protocomm_set_security(pc_, kSessionEndpoint,
                                         &protocomm_security2, &params));
}

// uses-cert: stamp GOLD 052F-E969-18EF-EB4B
StepResult IdfProtocommApi::addEndpoint(const char* name,
                                        EndpointBinding& binding)
{
    return stepOf(protocomm_add_endpoint(pc_, name, runCommand, &binding));
}

// uses-cert: stamp GOLD BE04-7B12-94D6-813A
StepResult IdfProtocommApi::registerSessionHandler(
    ble_maint::SessionGate& gate)
{
    const StepResult session = stepOf(
        esp_event_handler_register(PROTOCOMM_SECURITY_SESSION_EVENT,
                                   ESP_EVENT_ANY_ID, onSessionEvent, &gate));
    if (session != StepResult::Done) {
        return session;
    }
    const StepResult transport = stepOf(
        esp_event_handler_register(PROTOCOMM_TRANSPORT_BLE_EVENT,
                                   ESP_EVENT_ANY_ID, onSessionEvent, &gate));
    if (transport != StepResult::Done) {
        static_cast<void>(esp_event_handler_unregister(
            PROTOCOMM_SECURITY_SESSION_EVENT, ESP_EVENT_ANY_ID,
            onSessionEvent));
    }
    return transport;
}

// uses-cert: stamp GOLD 5CEA-4160-8ADB-AC52
StepResult IdfProtocommApi::unregisterSessionHandler()
{
    const StepResult transport = stepOf(esp_event_handler_unregister(
        PROTOCOMM_TRANSPORT_BLE_EVENT, ESP_EVENT_ANY_ID, onSessionEvent));
    const StepResult session = stepOf(esp_event_handler_unregister(
        PROTOCOMM_SECURITY_SESSION_EVENT, ESP_EVENT_ANY_ID, onSessionEvent));
    return transport == StepResult::Done ? session : transport;
}

// uses-cert: stamp GOLD 3D57-C135-AB6C-4465
StepResult IdfProtocommApi::stopBle()
{
    return stepOf(protocomm_ble_stop(pc_));
}

// uses-cert: stamp GOLD EE16-7349-6A01-2DC8
void IdfProtocommApi::destroy()
{
    protocomm_delete(pc_);
    pc_ = nullptr;
}

// uses-cert: stamp GOLD 4267-87D4-A67C-CF7C
bool IdfProtocommApi::hostSynced() const
{
    return ble_hs_synced() != 0;
}

}  // namespace ble_shell
