// uses-cert: stamp-file GOLD 95D6-C9C8-9C9C-8819
/// @file
/// The installation on the long worker: the worker is taken for all of it,
/// and the deadline gives it back.

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>

#include "../net_shell/fake_long_parts.hpp"
#include "../recovery_core/installer_fakes.hpp"
#include "api/route_table.hpp"
#include "board_fakes.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_timing_apis.hpp"
#include "net_shell/long_route.hpp"
#include "net_shell/long_worker_task.hpp"
#include "recovery_shell/recovery_job.hpp"

namespace {

using recovery::InstallStage;

/// The site offers the image the source serves.
// uses-cert: stamp GOLD 93B1-DEE6-8DE8-3BC1
class Offer final : public api::IRecoveryOffer {
public:
    std::optional<recovery::RecoveryEntry> offered;

    // uses-cert: stamp GOLD 42E4-C5BC-0049-C250
    std::optional<recovery::RecoveryEntry> read() const override
    {
        return offered;
    }
};

/// Keeps the last snapshot.
// uses-cert: stamp GOLD 2237-3E89-C9CA-B514
class LastSnapshot final : public recovery_shell::IInstallObserver {
public:
    recovery_shell::InstallSnapshot last;

    // uses-cert: stamp GOLD 8F33-CF1A-05A0-9C45
    void onInstall(const recovery_shell::InstallSnapshot& snapshot) override
    {
        last = snapshot;
    }
};

/// Between two moves of the installation, what the test wants done.
// uses-cert: stamp GOLD 99FA-0BD5-EF2C-BC7B
class Pause final : public boot::IDelay {
public:
    std::function<void()> meanwhile;

    // uses-cert: stamp GOLD 5BF7-D424-2B1F-48D4
    void wait(core::Delay<core::ms>) override { meanwhile(); }
};

/// The row of the API with that path.
// uses-cert: stamp GOLD B43B-0C80-79F7-C87E
const api::ApiRoute& rowOf(std::string_view path)
{
    return *std::ranges::find(api::kLongRoutes, path, &api::ApiRoute::path);
}

/// The Wi-Fi scan and the station search of the API, on one worker.
// uses-cert: stamp GOLD E4AD-3E56-1BF9-154B
struct Scans {
    // uses-cert: stamp GOLD 773C-E6EA-23AB-9179
    explicit Scans(net_shell::ILongWorker& worker)
        : wifi{endpoint, worker, deferring, rowOf(api::kWifiScanPath)},
          stations{endpoint, worker, deferring, rowOf(api::kTunerScanPath)}
    {
    }

    net_shell_test::FakeDeferringApi deferring;
    net_shell_test::FakeLongEndpoint endpoint;
    net_shell::LongRoute wifi;
    net_shell::LongRoute stations;

    /// Asks for both scans.
    // uses-cert: stamp GOLD C9C0-5446-5CA6-32F6
    void ask()
    {
        boot_shell_test::FakeHttpExchange first{"{}"};
        wifi.onRequest(first);
        boot_shell_test::FakeHttpExchange second{"{}"};
        stations.onRequest(second);
    }
};

/// The radio, the site and what the job tells.
// uses-cert: stamp GOLD CEE8-5CBE-BCF1-E13D
struct RadioParts {
    recovery_test::Radio radio;
    Offer offer;
    Pause pause;
    LastSnapshot observer;
};

/// A long worker that stops after the pass that runs its job.
// uses-cert: stamp GOLD 4B2A-7B6F-284C-EAD8
struct WorkerParts {
    boot_shell_test::FakeEspTaskApi tasks;
    net_shell_test::FakeWorkSignal signal;
    net_shell_test::StoppableRun run;
    net_shell::LongWorkerTask worker{tasks, signal, run};
};

/// The job on the worker, and the scans that want the same worker.
// uses-cert: stamp GOLD AB2D-1FE9-78F7-908F
struct Rig : RadioParts, WorkerParts {
    recovery_shell_test::FakeBoard board;
    recovery_shell::RecoveryJob job{
        {offer, radio.ports(), board.lock, pause, observer}};
    Scans scans{worker};

    // uses-cert: stamp GOLD 2D46-F3E7-6DF1-2A3F
    Rig()
    {
        offer.offered = recovery_test::entryOf(radio.source.published);
    }

    /// Submits the job and lets the worker run it.
    // uses-cert: stamp GOLD 17A4-D7FE-8CB2-EF50
    void install()
    {
        ASSERT_TRUE(worker.submitJob(job));
        worker.run();
    }
};

// uses-cert: stamp GOLD 67A6-9F91-525E-B6E5
TEST(RecoveryWorker, RefusesAWifiScanAndAStationSearchAsBusy)
{
    Rig rig;
    rig.pause.meanwhile = [&rig] {
        rig.run.stop();
        rig.scans.ask();
    };
    const auto busy = api::portFailureResponse(api::PortDomain::System,
                                               api::PortFailure::Busy);

    rig.install();

    EXPECT_EQ(rig.observer.last.stage, InstallStage::Done);
    ASSERT_FALSE(rig.scans.deferring.held.empty());
    for (const auto& request : rig.scans.deferring.held) {
        ASSERT_TRUE(request.answer);
        EXPECT_EQ(request.answer->status, busy.status);
        EXPECT_EQ(request.answer->body, busy.body);
    }
}

// uses-cert: stamp GOLD B020-C1C9-BD76-BD65
TEST(RecoveryWorker, IsGivenBackWhenTheDeadlinePasses)
{
    Rig rig;
    rig.pause.meanwhile = [&rig] {
        rig.run.stop();
        rig.radio.clock.at =
            rig.radio.clock.at + recovery::kInstallDeadline;
    };

    rig.install();

    EXPECT_EQ(rig.observer.last.last, recovery::InstallRefusal::Deadline);
    EXPECT_FALSE(rig.board.domain.gate.otaLocked());
    EXPECT_EQ(rig.board.claim.holder(), recovery_shell::FlashUser::Nobody);
    EXPECT_TRUE(rig.worker.submitJob(rig.job));
}

}  // namespace
