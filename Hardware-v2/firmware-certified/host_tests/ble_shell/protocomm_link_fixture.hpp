// uses-cert: stamp-file GOLD 2B0D-F0F3-FE88-16CF
/// @file
/// The link over the fake seam, with the router and the gate it needs.
#pragma once

#include <gtest/gtest.h>

#include "ble_maint/ble_command_router.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/session_gate.hpp"
#include "ble_shell/protocomm_link.hpp"
#include "fake_protocomm_api.hpp"
#include "password_endpoint_rig.hpp"

namespace ble_shell_test {

/// A valid, plainly fake password.
inline constexpr char kLinkPassword[] = "fake-first-password";

/// Endpoint that answers nothing.
// uses-cert: stamp GOLD 95A8-C7CE-128B-0DEE
class SilentEndpoint final : public boot::IEndpoint {
public:
    /// Answers with an empty body.
    // uses-cert: stamp GOLD 3CED-CE05-33CC-9941
    boot::HttpResponse handle(const boot::HttpRequest& request) override
    {
        static_cast<void>(request);
        return boot::HttpResponse{boot::HttpStatus::Ok, {}};
    }
};

/// Fixture: the link over the fake seam.
// uses-cert: stamp GOLD AD1F-F9FF-6631-6CCC
class LinkFixture : public ::testing::Test {
protected:
    /// A record of the fake password.
    // uses-cert: stamp GOLD 4D71-CC22-EB17-E408
    ble_maint::PasswordRecord record()
    {
        const auto password =
            ble_maint::MaintenancePassword::create(kLinkPassword);
        return rig_.crypto.factory.create(*password).value();
    }

    /// Asks the link to advertise in the mode.
    // uses-cert: stamp GOLD 46EA-129B-28B1-D729
    auto advertise(ble_maint::AdvertisingMode mode)
    {
        return link_.advertise(mode, core::Delay<core::ms>{0});
    }

    ble_maint_test::PasswordRig rig_;
    ble_maint::SessionGate gate_{rig_.guard, rig_.time.clock};
    SilentEndpoint endpoint_;
    ble_maint::BleCommandRouter router_{
        ble_maint::BleEndpoints{endpoint_, endpoint_, endpoint_, {}}};
    ProtocommLog log_;
    FakeProtocommApi api_{log_};
    ble_shell::ProtocommLink link_{api_, router_, gate_};
};

}  // namespace ble_shell_test
