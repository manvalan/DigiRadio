// uses-cert: stamp-file GOLD D51C-037C-D1F7-6052
/// @file
/// Fixture of the host tests of the maintenance service: the service over
/// fakes, and what the tests watch.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/ble_service.hpp"
#include "ble_maint/sampled_ble_window.hpp"
#include "boot/health_render.hpp"
#include "boot/health_sections.hpp"
#include "fake_ble_transport.hpp"
#include "fake_password_store.hpp"
#include "password_endpoint_rig.hpp"
#include "password_test_constants.hpp"
#include "../instant_at.hpp"

using test_time::at;

/// A duration of the service.
using Delay = core::Delay<core::ms>;

using ble_maint::AdvertisingMode;
using ble_maint::BleState;
using ble_maint_test::PasswordRig;

/// The health members of the record, with nothing and with a newer record.
inline constexpr char kNoRecordNews[] = R"("ble_record":null)";
inline constexpr char kNewerRecordNews[] = R"("ble_record":"newer_record")";

/// A valid, plainly fake password.
inline constexpr char kPassword[] = "fake-first-password";

/// What the tests watch besides the transport: how many checks of the record
/// ran, and the state the service published.
// uses-cert: stamp GOLD B648-026F-3142-35A8
struct Observed {
    /// Checks of the record the test has made due so far.
    std::uint32_t checks = 0;

    /// State the service publishes for the health card.
    boot::BleStatusCell status;

    /// Health member the service writes.
    ble_maint::RecordHealthSection record;
};

/// The window of the service over a fake link, the boot at zero.
// uses-cert: stamp GOLD 4EED-D4FB-3242-D2BA
struct WindowRig {
    /// Reads the sessions of the gate, which must outlive the rig.
    // uses-cert: stamp GOLD 336C-4ECB-00B3-DF78
    explicit WindowRig(const ble_maint::SessionGate& gate)
        : window(ble_maint::BleWindowSources{link, gate, cell}, at(Delay{0}))
    {
    }

    /// The station, set by the test.
    ble_maint_test::FakeLink link;
    /// The window as published at each tick.
    ble_maint::BleWindowCell cell;
    /// The window the service reads.
    ble_maint::SampledBleWindow window;
};

/// Fixture: a service over a store that the test fills, a fake transport and
/// a window over a fake link, the boot at zero.
// uses-cert: stamp GOLD 7F58-BF3A-72B6-B050
class ServiceFixture : public ::testing::Test {
protected:
    PasswordRig rig_;
    ble_maint_test::TransportLog transportLog_;
    ble_maint_test::FakeTransport transport_{transportLog_};
    ble_maint::SessionGate gate_{rig_.guard, rig_.time.clock};
    Observed observed_;
    WindowRig windows_{gate_};
    ble_maint::BleService service_{ble_maint::BleServiceParts{
        rig_.store, transport_, windows_.window, gate_, observed_.status,
        observed_.record}};

    /// Ticks at the time of the next check of the record.
    // uses-cert: stamp GOLD AE8A-A633-A1E9-AB38
    void nextCheck()
    {
        service_.tick(at(ble_maint::kBleRecheck * ++observed_.checks));
    }

    /// Wrong passwords enough to make the next sessions wait.
    // uses-cert: stamp GOLD C01F-ECC7-E844-508A
    void startAWait()
    {
        for (std::size_t index = 0;
             index < ble_maint::kBleFailuresBeforeWait; ++index) {
            gate_.failed();
        }
    }

    /// Ticks just before the wait is over, when nothing may be asked of the
    /// transport, then at its end, when one new start must be.
    // uses-cert: stamp GOLD 6C64-588D-FCBD-A325
    void expectAttemptAfter(Delay from, Delay wait)
    {
        const std::size_t before = transportLog_.startAttempts;
        service_.tick(at(from + wait - Delay{1}));
        EXPECT_EQ(transportLog_.startAttempts, before) << wait.value();
        service_.tick(at(from + wait));
        EXPECT_EQ(transportLog_.startAttempts, before + 1) << wait.value();
    }

    /// The health card with the member of the record.
    // uses-cert: stamp GOLD EC2D-E6F6-7A80-FC18
    std::string card() const
    {
        const auto list = std::to_array<const boot::IHealthSection*>(
            {&observed_.record});
        const auto sections = boot::HealthSections::create(list);
        return boot::renderHealth(boot::HealthReport{}, boot::BuildInfo{},
                                  sections.value());
    }
};
