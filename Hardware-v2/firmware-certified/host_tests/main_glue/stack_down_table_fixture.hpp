// uses-cert: stamp-file GOLD 3508-B9DF-17D6-622A
/// @file
/// A board, confirmed or on trial, built over the real network stack,
/// starter, BLE service and link, with the pieces of a row failing.
#pragma once

#include <cstddef>
#include <string>
#include <tuple>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "application_fixtures.hpp"
#include "ble_maint/ble_service.hpp"
#include "ble_shell/protocomm_link.hpp"
#include "ble_stack_down_fixture.hpp"
#include "boot/boot_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/network_stack.hpp"
#include "fake_ble_transport.hpp"
#include "fake_protocomm_api.hpp"
#include "network_up_fixtures.hpp"
#include "password_endpoint_rig.hpp"
#include "protocomm_link_fixture.hpp"

namespace table_test {

/// Whether a piece of the start works.
enum class Piece { Works, Fails };

/// Who the running image is trusted to be.
enum class Trust {
    /// Valid: it never leaves.
    Confirmed,
    /// On trial, with the safe slot empty.
    OnTrialWithoutSafe,
};

/// The pieces of one row.
// uses-cert: stamp GOLD 0EA7-BEF4-76B5-543D
struct Faults {
    /// esp_netif_init.
    Piece netif;
    /// The default event loop.
    Piece loop;
    /// The boot server.
    Piece http;
    /// The start of the Wi-Fi task.
    Piece wifiTask;
};

/// The row as the test parameter gives it.
using Row = std::tuple<Piece, Piece, Piece, Piece, Trust>;

/// The pieces of the row.
// uses-cert: stamp GOLD 94FD-6838-D3D7-2005
inline Faults faultsOf(const Row& row)
{
    const auto [netif, loop, http, wifiTask, trust] = row;
    return {netif, loop, http, wifiTask};
}

/// The netif seam of a row.
// uses-cert: stamp GOLD 05A0-92E9-8341-3BED
class RowNetifApi final : public boot_shell::IEspNetifApi {
public:
    /// Fails the pieces the row fails; the faults must outlive it.
    // uses-cert: stamp GOLD 7379-52A8-68E3-F2E8
    explicit RowNetifApi(const Faults& faults) noexcept : faults_(faults) {}

    /// The netif of the row.
    // uses-cert: stamp GOLD BD44-3283-518A-5412
    boot_shell::EspResult<void> initNetif() override
    {
        return answer(faults_.netif);
    }

    /// The loop of the row.
    // uses-cert: stamp GOLD AB30-EC70-4847-ADBF
    boot_shell::EspResult<void> createEventLoop() override
    {
        return answer(faults_.loop);
    }

private:
    // uses-cert: stamp GOLD 5B18-C6E8-1A1D-9FE8
    static boot_shell::EspResult<void> answer(Piece piece)
    {
        using Result = boot_shell::EspResult<void>;
        return piece == Piece::Works
                   ? Result{}
                   : Result{std::unexpected(boot_shell::kEspFail)};
    }

    const Faults& faults_;
};

/// The BLE of the board over the fake seam.
// uses-cert: stamp GOLD 24CF-3045-FEAF-1CCA
struct RowBle {
    /// Holds a password.
    // uses-cert: stamp GOLD D650-F50A-4B7E-E11E
    RowBle() { rig.installPassword(ble_shell_test::kLinkPassword); }

    /// Store, guard and clock.
    ble_maint_test::PasswordRig rig;
    /// Gate of the sessions.
    ble_maint::SessionGate gate{rig.guard, rig.time.clock};
    /// Endpoint of every command.
    ble_shell_test::SilentEndpoint silent;
    /// Router of the commands.
    ble_maint::BleCommandRouter router{
        ble_maint::BleEndpoints{silent, silent, silent, {}}};
    /// The seam and what it saw.
    ble_shell_test::Seam seam;
    /// The real link.
    ble_shell::ProtocommLink link{seam.api, router, gate};
    /// Wi-Fi link and published state.
    ble_shell_test::ServiceSurroundings around{gate};
};

/// The board of one row.
// uses-cert: stamp GOLD CAB1-65F7-F29B-D1BA
class StackDownTableTest : public ApplicationTest,
                           public testing::WithParamInterface<Row> {
protected:
    // uses-cert: stamp GOLD F38E-B53F-73F7-0164
    StackDownTableTest()
    {
        conditions_.image.setState(boot::BootImageState::Valid);
        arrangeFaults();
        arrangeTrust();
    }

    /// Runs the start order, then hands over the application server.
    // uses-cert: stamp GOLD 326E-35C1-D8A5-2FD7
    void boot()
    {
        static_cast<void>(app_.startOrder());
        up_.starter.serveApp({up_.server, network_.stackStatus});
    }

    /// Ticks the confirm task and the BLE task for half an hour. The session
    /// handler is refused while there is no event loop, as ESP-IDF does.
    // uses-cert: stamp GOLD 0E20-310D-095A-03A8
    void runHalfAnHour()
    {
        for (std::size_t tick = 0; tick < boot_test::kHalfHourTicks; ++tick) {
            const auto now = test_time::at(
                boot::kConfirmPoll * static_cast<std::int64_t>(tick));
            static_cast<void>(app_.confirmTick(now));
            followTheLoop();
            service_.tick(now);
        }
    }

    /// Whether the Wi-Fi task runs.
    // uses-cert: stamp GOLD 8FA5-26B5-6456-0751
    [[nodiscard]] bool wifiTaskRuns() const
    {
        return up_.fakes.tasks.started().has_value();
    }

    /// The pieces of this row.
    Faults faults_ = faultsOf(GetParam());
    /// The netif seam.
    RowNetifApi netif_{faults_};
    /// The real network stack.
    boot_shell::NetworkStack stack_{netif_};
    /// The real starter.
    up_test::StarterRig up_;
    /// The BLE.
    RowBle ble_;
    /// The real service.
    ble_maint::BleService service_{ble_maint::BleServiceParts{
        ble_.rig.store, ble_.link, ble_.around.window, ble_.gate,
        ble_.around.status, ble_.around.record}};
    /// The application over all of it.
    boot::Application app_{boot::Services{
        guarding_.guard, recovery_.services(),
        {stack_, network_.credentials, network_.wifi, network_.http,
         network_.presence, network_.stackStatus, up_.starter},
        health_, selfTest_, conditions_.conditions(), network_.waysIn}};

private:
    // uses-cert: stamp GOLD EBE4-2176-A872-D144
    void arrangeFaults()
    {
        if (faults_.http == Piece::Fails) {
            network_.http.failStart();
        }
        if (faults_.wifiTask == Piece::Fails) {
            up_.fakes.tasks.failWith(boot_shell::kEspFail);
        }
    }

    /// On trial the safe slot is empty and, the stack being down, the
    /// network checks of the self-test do not run.
    // uses-cert: stamp GOLD 9B7A-8119-FDF5-4709
    void arrangeTrust()
    {
        if (std::get<Trust>(GetParam()) == Trust::Confirmed) {
            return;
        }
        conditions_.image.setState(boot::BootImageState::PendingVerify);
        recovery_.slots.setContent(kSecondSlot, boot::SlotContent::Empty);
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(boot::CheckId::Wifi, boot::CheckResult::NotRun);
        report.record(boot::CheckId::HttpLoopback,
                      boot::CheckResult::NotRun);
        selfTest_.setReport(report);
    }

    // uses-cert: stamp GOLD 4946-420F-58EE-913E
    void followTheLoop()
    {
        if (stack_.eventLoopReady()) {
            ble_.seam.log.refused.erase("register");
            return;
        }
        ble_.seam.log.refused.insert("register");
    }
};

}  // namespace table_test
