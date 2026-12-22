// uses-cert: stamp-file GOLD 5A6E-E7E7-99D9-9922
/// @file
/// BLE transport on protocomm and NimBLE: the secure session, the
/// command endpoints, and the session events that feed the gate.

#include "ble_shell/idf_ble_transport.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>

#include "ble_maint/device_name.hpp"
#include "esp_event.h"
#include "esp_mac.h"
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

/// The names and characteristics of the endpoints, in the IDF type.
// uses-cert: stamp GOLD 6049-942C-D439-853C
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
// uses-cert: stamp GOLD 76C3-696D-B88D-9F4A
std::string boardDeviceName()
{
    ble_maint::BoardMac mac{};
    static_cast<void>(esp_read_mac(mac.data(), ESP_MAC_BT));
    return ble_maint::deviceName(mac);
}

/// The configuration of the BLE side of protocomm.
// uses-cert: stamp GOLD 48CB-BA12-D121-80F1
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

// uses-cert: stamp GOLD 0B44-6FEC-06EC-0C8C
IdfBleTransport::IdfBleTransport(ble_maint::BleCommandRouter& router,
                                 ble_maint::SessionGate& gate) noexcept
    : gate_(gate),
      bindings_{{{&router, commands::CommandId::Status},
                 {&router, commands::CommandId::WifiSet},
                 {&router, commands::CommandId::SafeRestart},
                 {&router, commands::CommandId::BtStatus},
                 {&router, commands::CommandId::BtPair}}},
      names_(endpointNames())
{
}

// uses-cert: stamp GOLD EEC5-2E37-9E8E-85C9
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

// uses-cert: stamp GOLD 0AE7-8FD1-3A0A-2026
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

// uses-cert: stamp GOLD 333A-CBF4-572D-4F58
void IdfBleTransport::stop()
{
    stopStack();
    salt_.clear();
    verifier_.clear();
}

// uses-cert: stamp GOLD 84B1-BDEC-2432-6564
void IdfBleTransport::startStack()
{
    pc_ = protocomm_new();
    if (pc_ != nullptr && !configureStack()) {
        stopStack();
    }
}

// uses-cert: stamp GOLD B595-20AA-B482-F375
bool IdfBleTransport::configureStack()
{
    const protocomm_security2_params_t params = {
        reinterpret_cast<const char*>(salt_.data()),
        static_cast<uint16_t>(salt_.size()),
        reinterpret_cast<const char*>(verifier_.data()),
        static_cast<uint16_t>(verifier_.size())};
    protocomm_ble_config_t config = bleConfig(names_);
    return protocomm_ble_start(pc_, &config) == ESP_OK &&
           protocomm_set_version(pc_, kProtoVersionEndpoint,
                                 kProtoVersion) == ESP_OK &&
           protocomm_set_security(pc_, kSessionEndpoint, &protocomm_security2,
                                  &params) == ESP_OK &&
           addCommandEndpoints() &&
           esp_event_handler_register(PROTOCOMM_SECURITY_SESSION_EVENT,
                                      ESP_EVENT_ANY_ID, onSessionEvent,
                                      &gate_) == ESP_OK;
}

// uses-cert: stamp GOLD B34F-6A5C-2711-6946
bool IdfBleTransport::addCommandEndpoints()
{
    for (std::size_t index = 0; index < bindings_.size(); ++index) {
        if (protocomm_add_endpoint(pc_, kCommandNames[index], runCommand,
                                   &bindings_[index]) != ESP_OK) {
            return false;
        }
    }
    return true;
}

// uses-cert: stamp GOLD 6342-D4AD-3B78-7A31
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

// uses-cert: stamp GOLD 5854-1FB5-03BA-244F
bool IdfBleTransport::stoppedCleanly() const noexcept
{
    return lastStopClean_;
}

}  // namespace ble_shell
