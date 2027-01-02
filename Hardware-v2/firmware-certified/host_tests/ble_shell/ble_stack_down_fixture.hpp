// uses-cert: stamp-file GOLD BD68-A04D-3C1C-ECD7
/// @file
/// The maintenance service over the real link, router and endpoints, with the
/// network stack being retried.
#pragma once

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "ble_maint/ble_constants.hpp"
#include "ble_maint/ble_service.hpp"
#include "ble_maint/sampled_ble_window.hpp"
#include "ble_maint/compact_status_endpoint.hpp"
#include "ble_maint/wifi_set_endpoint.hpp"
#include "ble_shell/protocomm_link.hpp"
#include "boot/network_stack_status.hpp"
#include "fake_ble_transport.hpp"
#include "fake_protocomm_api.hpp"
#include "password_endpoint_rig.hpp"
#include "protocomm_link_fixture.hpp"

namespace ble_shell_test {

/// The network the wifi-set of these tests sends: plainly fake.
inline constexpr char kWifiSetSsid[] = "test-ssid";
/// Its body.
inline constexpr char kWifiSetBody[] =
    R"({"ssid":"test-ssid","password":"fake-pass-for-tests"})";

/// Health of a board whose network stack is what the cell says.
// uses-cert: stamp GOLD C2DB-33FC-D4F2-BDA6
class CellHealthSource final : public boot::IHealthSource {
public:
    /// Reads the cell, which must outlive it.
    // uses-cert: stamp GOLD A935-4F5F-FEB6-6475
    explicit CellHealthSource(
        const boot::NetworkStackStatusCell& stack) noexcept
        : stack_(stack)
    {
    }

    /// A report with the state of the stack.
    // uses-cert: stamp GOLD D0AC-9583-604E-87F3
    boot::HealthReport report() const override
    {
        boot::HealthReport report{};
        report.radio.stack.status = stack_.get();
        report.radio.stack.attempts = stack_.attempts();
        return report;
    }

private:
    const boot::NetworkStackStatusCell& stack_;
};

/// Sink that keeps the name of the last network saved.
// uses-cert: stamp GOLD 969F-AAED-FE82-FEB9
class KeepingSink final : public boot::IWifiCredentialSink {
public:
    /// Keeps the name.
    // uses-cert: stamp GOLD 7356-4827-921F-6EF2
    std::expected<void, boot::CredError> save(
        const boot::WifiCredentials& credentials) override
    {
        ssid_ = std::string(credentials.ssid());
        return {};
    }

    /// The name last saved.
    // uses-cert: stamp GOLD F879-DF69-CB58-7113
    [[nodiscard]] const std::string& savedSsid() const noexcept
    {
        return ssid_;
    }

private:
    std::string ssid_;
};

/// What the status command reads.
// uses-cert: stamp GOLD 8324-5137-8924-36E4
struct CompactSources {
    /// Stack of the board, being retried.
    boot::NetworkStackStatusCell stack;
    /// Health over that stack.
    CellHealthSource health{stack};
    /// State of the Bluetooth module.
    boot::BtStatusCell bt;
    /// State of the recovery.
    boot::SafeReturnStatusCell safeReturn;
};

/// Where wifi-set stores.
// uses-cert: stamp GOLD AC28-8BF7-CD73-70A1
struct WifiStore {
    /// Keeps the last network.
    KeepingSink sink;
    /// No update is received.
    setup_ap_test::FakeUpdateState update;
};

/// The router over the real endpoints, on a board whose stack is being
/// retried.
// uses-cert: stamp GOLD D894-5128-0C34-BF32
struct StackDownEndpoints {
    /// Starts with the stack in Retrying.
    // uses-cert: stamp GOLD 626D-59B1-8DB6-7CEB
    StackDownEndpoints()
    {
        sources.stack.set(boot::NetworkStackStatus::Retrying,
                          boot::StackAttempts{}.next());
    }

    /// Sources of the status.
    CompactSources sources;
    /// The status command.
    ble_maint::CompactStatusEndpoint status{
        sources.health, boot::BuildInfo{"fw"}, sources.bt,
        sources.safeReturn};
    /// Store of wifi-set.
    WifiStore store;
    /// The wifi-set command.
    ble_maint::WifiSetEndpoint wifiSet{store.sink, store.update};
    /// Endpoint of the other commands.
    SilentEndpoint other;
    /// Router of the commands.
    ble_maint::BleCommandRouter router{
        ble_maint::BleEndpoints{status, wifiSet, other, {}}};
};

/// The fake seam and what it saw.
// uses-cert: stamp GOLD 7393-254C-C9FA-718E
struct Seam {
    /// Calls and answers.
    ProtocommLog log;
    /// The seam.
    FakeProtocommApi api{log};
};

/// What the service works with besides the store and the link.
// uses-cert: stamp GOLD C1B7-CE4C-FD09-F321
struct ServiceSurroundings {
    /// The window reads the sessions of the gate, which must outlive it; the
    /// boot is at zero.
    // uses-cert: stamp GOLD 791C-9E96-698B-385D
    explicit ServiceSurroundings(const ble_maint::SessionGate& gate)
        : window(ble_maint::BleWindowSources{wifi, gate, cell},
                 test_time::at(core::Delay<core::ms>{0}))
    {
    }

    /// The Wi-Fi link, down.
    ble_maint_test::FakeLink wifi;
    /// State published for health.
    boot::BleStatusCell status;
    /// Health member of the record.
    ble_maint::RecordHealthSection record;
    /// The window as published.
    ble_maint::BleWindowCell cell;
    /// The window of the service, over the link.
    ble_maint::SampledBleWindow window;
};

/// Fixture: service, link, router and endpoints with a password stored.
// uses-cert: stamp GOLD 8632-60CF-2AB4-569A
class StackDownFixture : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 917E-EFCB-8DC1-56EF
    StackDownFixture() { rig_.installPassword(kLinkPassword); }

    /// Ticks the service at the given time from the start.
    // uses-cert: stamp GOLD 8A28-DCCE-C686-9205
    void tickAt(core::Delay<core::ms> time)
    {
        service_.tick(test_time::at(time));
    }

    /// Sends a command as protocomm does, to the endpoint of that name.
    // uses-cert: stamp GOLD 5032-7A13-A22A-60AD
    boot::HttpResponse send(const std::string& name, std::string_view body)
    {
        const ble_shell::EndpointBinding& binding =
            *seam_.log.endpoints.at(name);
        return binding.router->run(binding.command, body);
    }

    /// Wrong passwords until the next sessions have to wait.
    // uses-cert: stamp GOLD 51FC-440C-D20B-5517
    void closeTheGate()
    {
        while (gate_.admit() == ble_maint::SessionVerdict::Admit) {
            gate_.failed();
        }
    }

    ble_maint_test::PasswordRig rig_;
    StackDownEndpoints board_;
    Seam seam_;
    ble_maint::SessionGate gate_{rig_.guard, rig_.time.clock};
    ble_shell::ProtocommLink link_{seam_.api, board_.router, gate_};
    ServiceSurroundings around_{gate_};
    ble_maint::BleService service_{ble_maint::BleServiceParts{
        rig_.store, link_, around_.window, gate_, around_.status,
        around_.record}};
};

}  // namespace ble_shell_test
