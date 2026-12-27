// uses-cert: stamp-file GOLD F6FF-6C24-7BE4-58E1
/// @file
/// ESP-IDF implementation of the protocomm seam: protocomm over NimBLE, with
/// the SRP secure session (security version 2). Compiled for the target only.
#pragma once

#include <array>

#include "ble_shell/ble_transport_constants.hpp"
#include "ble_shell/protocomm_api.hpp"
#include "protocomm.h"
#include "protocomm_ble.h"

namespace ble_shell {

/// Translates each call of the seam into the one of ESP-IDF.
// uses-cert: stamp GOLD C9A6-1985-DC5C-F764
class IdfProtocommApi final : public IProtocommApi {
public:
    /// Has no instance yet.
    IdfProtocommApi() noexcept;

    /// protocomm_new.
    void create() override;

    /// Whether protocomm_new gave an instance.
    [[nodiscard]] bool created() const override;

    /// protocomm_ble_start, with the name of this board.
    [[nodiscard]] StepResult startBle() override;

    /// protocomm_set_version.
    [[nodiscard]] StepResult setVersion() override;

    /// protocomm_set_security, version 2.
    [[nodiscard]] StepResult setSecurity(const SrpKeys& keys) override;

    /// protocomm_add_endpoint.
    [[nodiscard]] StepResult addEndpoint(const char* name,
                                         EndpointBinding& binding) override;

    /// esp_event_handler_register of the session events.
    [[nodiscard]] StepResult registerSessionHandler(
        ble_maint::SessionGate& gate) override;

    /// esp_event_handler_unregister of the session events.
    [[nodiscard]] StepResult unregisterSessionHandler() override;

    /// protocomm_ble_stop.
    [[nodiscard]] StepResult stopBle() override;

    /// protocomm_delete.
    void destroy() override;

    /// ble_hs_synced.
    [[nodiscard]] bool hostSynced() const override;

private:
    std::array<protocomm_ble_name_uuid_t, kBleEndpointCount> names_;
    protocomm_t* pc_ = nullptr;
};

}  // namespace ble_shell
