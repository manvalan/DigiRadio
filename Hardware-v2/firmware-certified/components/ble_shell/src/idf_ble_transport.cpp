// uses-cert: stamp-file GOLD 278C-5AB7-4B91-0D1A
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
// uses-cert: stamp GOLD A361-00C1-B729-2AFF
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
// uses-cert: stamp GOLD 05A6-270F-1598-C83B
std::string_view bodyOf(const uint8_t* in, ssize_t length)
{
    if (in == nullptr || length <= 0) {
        return {};
    }
    return std::string_view(reinterpret_cast<const char*>(in),
                            static_cast<std::size_t>(length));
}

/// Runs the command of the endpoint binding on the body.
// uses-cert: stamp GOLD 1F05-595D-CDC1-A505
boot::HttpResponse runBound(void* priv, std::string_view body)
{
    const auto* binding = static_cast<const EndpointBinding*>(priv);
    return binding->router->run(binding->command, body);
}

/// Called by protocomm for a command endpoint, after the secure session.
/// Six parameters: the signature is fixed by protocomm_req_handler_t.
// uses-cert: stamp GOLD 559E-87D3-3BBE-515E
// uses-cert: external-signature[protocomm_req_handler_t] ESP-IDF 6.1
esp_err_t runCommand(
    uint32_t, const uint8_t* in, ssize_t inlen, uint8_t** out,
    ssize_t* outlen, void* priv)
{
    const auto answer = runBound(priv, bodyOf(in, inlen));
    return reply(answer.body, out, outlen);
}

/// Called on the event loop when a secure session ends its setup: a wrong
/// password counts as a failure, a good one clears the failures.
// uses-cert: stamp GOLD 3BA7-E42B-7947-754E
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
// uses-cert: stamp GOLD 15DA-DFF0-EEEE-682F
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
// uses-cert: stamp GOLD 7F32-8749-DCEA-C870
std::string boardDeviceName()
{
    ble_maint::BoardMac mac{};
    static_cast<void>(esp_read_mac(mac.data(), ESP_MAC_BT));
    return ble_maint::deviceName(mac);
}

/// The configuration of the BLE side of protocomm.
// uses-cert: stamp GOLD 1442-8324-4B0E-E2D0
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

// uses-cert: stamp GOLD C935-6D93-48E0-ADE9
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

// uses-cert: stamp GOLD DB94-C195-619B-CBC1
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

// uses-cert: stamp GOLD C3E5-7432-24C9-E771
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

// uses-cert: stamp GOLD D424-E02D-6DAB-D787
void IdfBleTransport::stop()
{
    stopStack();
    salt_.clear();
    verifier_.clear();
}

// uses-cert: stamp GOLD DED2-5BD4-E78C-C8D4
void IdfBleTransport::startStack()
{
    pc_ = protocomm_new();
    if (pc_ != nullptr && !configureStack()) {
        stopStack();
    }
}

// uses-cert: stamp GOLD 46DC-DF9D-3650-4955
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

// uses-cert: stamp GOLD EDA0-FFF3-20CE-DD1B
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

// uses-cert: stamp GOLD E1C9-143B-BF92-A631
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

// uses-cert: stamp GOLD 2B59-5310-C3EA-791B
bool IdfBleTransport::stoppedCleanly() const noexcept
{
    return lastStopClean_;
}

}  // namespace ble_shell
