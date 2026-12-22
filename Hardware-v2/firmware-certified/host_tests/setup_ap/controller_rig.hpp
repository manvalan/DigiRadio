// uses-cert: stamp-file GOLD 25E7-AB7A-B877-4C0F
/// @file
/// A controller with a scripted network and a recorded access point.
#pragma once

#include <expected>
#include <string>
#include <vector>

#include "ap_test_constants.hpp"
#include "ble_maint/fake_board_ap_secret.hpp"
#include "instant_at.hpp"
#include "setup_ap/access_point_controller.hpp"
#include "setup_ap/board_ap_config.hpp"

namespace setup_ap_test {

/// A station that is on the network when the test says so.
// uses-cert: stamp GOLD 56C1-3355-E4E9-8280
class FakeStation final : public boot::IWifi {
public:
    /// Set by the test.
    bool connected = false;

    /// Not used by the access point.
    // uses-cert: stamp GOLD 06F0-4966-C851-05D6
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials&) override
    {
        return {};
    }

    /// What the test set.
    // uses-cert: stamp GOLD 3F11-7619-D586-FE85
    bool isConnected() const override { return connected; }

    /// Not used by the access point.
    // uses-cert: stamp GOLD EE14-FB2B-EC2A-4440
    std::string ipAddress() const override { return {}; }
};

/// An update the test switches on.
// uses-cert: stamp GOLD 4EF4-C0BE-798D-0748
class FakeOtaFlag final : public boot::IOtaState {
public:
    /// Set by the test.
    bool running = false;

    /// What the test set.
    // uses-cert: stamp GOLD 350D-E09A-7E09-5EE0
    bool inProgress() const override { return running; }
};

/// Records the calls and fails when told to.
// uses-cert: stamp GOLD 5797-A423-1889-B8CF
class FakeAccessPoint final : public setup_ap::IAccessPoint {
public:
    /// Names of the calls, in order.
    std::vector<std::string> calls;
    /// Set by the test to make every call fail.
    bool broken = false;

    /// Records the name of the network.
    // uses-cert: stamp GOLD C895-2B9F-F5ED-85F2
    std::expected<void, setup_ap::ApError> start(
        const setup_ap::ApConfig& config) override
    {
        return record("start " + std::string(config.ssid.text()));
    }

    /// Records the closing.
    // uses-cert: stamp GOLD 87EA-7107-9558-4D9A
    std::expected<void, setup_ap::ApError> stop() override
    {
        return record("stop");
    }

private:
    // uses-cert: stamp GOLD C813-3A4B-B006-B91E
    std::expected<void, setup_ap::ApError> record(const std::string& call)
    {
        calls.push_back(call);
        if (broken) {
            return std::unexpected(setup_ap::ApError::Radio);
        }
        return {};
    }
};

/// Everything the controller watches.
// uses-cert: stamp GOLD 5DA7-8BE9-A1A6-3817
struct FakeNetwork {
    FakeStation station;
    boot::CredentialPresenceCell presence;
    FakeOtaFlag update;
};

/// The controller and everything around it.
// uses-cert: stamp GOLD 90C7-F2DA-385C-EE6D
struct ControllerRig {
    FakeNetwork network;
    FakeAccessPoint accessPoint;
    ble_maint_test::FakeBoardApSecret record;
    setup_ap::BoardApConfig config{record, core::MacAddress(kMac)};
    setup_ap::ApStateCell state;
    setup_ap::AccessPointController controller{
        {{network.station, network.presence, network.update},
         accessPoint,
         config,
         state,
         setup_ap::kDefaultApTiming}};

    /// A prepared board with nothing stored for the home network.
    // uses-cert: stamp GOLD 4CDE-B9C2-74A6-1A26
    ControllerRig()
    {
        record.held = kBoardPassphrase;
        network.presence.set(boot::CredentialPresence::Missing);
    }

    /// One period of the Wi-Fi task.
    // uses-cert: stamp GOLD 1FA4-D2D2-CCC4-B7A2
    void tickAt(core::Delay<core::ms> since)
    {
        controller.tick(test_time::at(since));
    }
};

}  // namespace setup_ap_test
