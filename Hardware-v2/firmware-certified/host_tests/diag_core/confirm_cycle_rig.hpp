// uses-cert: stamp-file GOLD 1631-7D07-85F0-D3C2
/// @file
/// The real confirm cycle over a filled registry, for the tests of the
/// peripherals in the self-test.
#pragma once

#include <array>

#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/trial_snapshot.hpp"
#include "boot_core/fakes.hpp"
#include "boot_core/fakes_io.hpp"
#include "diag/self_test_with_peripherals.hpp"
#include "diag_fakes.hpp"
#include "diag_test_constants.hpp"
#include "instant_at.hpp"
#include "self_test_fixtures.hpp"

namespace diag_test {

using diag::Outcome;

/// The confirm window as an uptime.
constexpr auto kWindowMs =
    core::convertTo<core::ms>(boot::kConfirmAnalogWindow);

/// The first instant of a cycle and one in the middle of the hour.
constexpr core::Delay<core::ms> kStartMs{0};
constexpr core::Delay<core::ms> kHalfMs{kWindowMs.value() / 2};

/// The ways a Required peripheral check can be other than passed and fresh.
enum class Trouble { Failed, NotRun, Stale };

/// Whether the board is joined to the home network.
enum class Link { Down, Up };

/// The chapter 1 self-test: its six checks pass, the peripherals are unset.
// uses-cert: stamp GOLD 2629-7A4B-EE53-1258
class FakeSelfTest final : public boot::ISelfTestSource {
public:
    /// Report the next read returns.
    boot::SelfTestReport stored = sixPassed();
    /// Number of rechecks so far.
    int rechecks = 0;

    // uses-cert: stamp GOLD 71F1-6EBE-2D43-2F0C
    [[nodiscard]] boot::SelfTestReport report() const override
    {
        return stored;
    }

    // uses-cert: stamp GOLD 6F23-ED82-B3ED-C6A5
    void recheck() override { ++rechecks; }

private:
    // uses-cert: stamp GOLD BB77-53F2-32ED-7F6D
    static boot::SelfTestReport sixPassed()
    {
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(boot::CheckId::Peripherals, boot::CheckResult::NotRun);
        return report;
    }
};

/// The fakes of the boot side the confirm cycle drives.
// uses-cert: stamp GOLD FE13-9847-8A0B-25AD
struct BootSide {
    fakes::CallLog log;
    fakes::FakeHealthSource health;
    fakes::FakeBootControl control{log};
    fakes::FakeConfirmation conditions;
};

/// The real confirm cycle over the registry, on a board with the analog
/// domain on since the boot, the consent given and the link up.
// uses-cert: stamp GOLD F18B-5D94-B445-FFF3
struct CycleRig {
    // uses-cert: stamp GOLD B2F7-934F-FDB5-0C1D
    explicit CycleRig(
        std::size_t skipped = diag::kPeripheralCheckCount)
        : filled{skipped}
    {
        board.conditions.stability.record(boot::StableWrite::Recorded);
        board.conditions.arrange(test_time::at(core::Delay<core::ms>{0}));
        setWifi(Link::Up);
    }

    /// Tells the Wi-Fi to the health source and to the Wi-Fi check.
    // uses-cert: stamp GOLD 9BB3-5A14-5E57-5484
    void setWifi(Link link)
    {
        const bool joined = link == Link::Up;
        boot::HealthReport report{};
        report.snapshot = boot::HealthSnapshot{test_time::at(kWindowMs),
                                               joined, true, false,
                                               boot::HistoryHealth::Ok};
        board.health.setReport(report);
        inner.stored.record(boot::CheckId::Wifi,
                            joined ? boot::CheckResult::Passed
                                   : boot::CheckResult::NotRun);
    }

    // uses-cert: stamp GOLD 6F39-4D87-5BF4-63CC
    void stepAt(core::Delay<core::ms> now)
    {
        static_cast<void>(cycle.step(test_time::at(now)));
    }

    /// Makes the first check other than passed and fresh.
    // uses-cert: stamp GOLD FDC8-0B4A-CF27-5F79
    void spoil(Trouble trouble)
    {
        auto& check = filled.checks.front();
        if (trouble == Trouble::Failed) {
            check.outcome = Outcome::Failed;
        } else if (trouble == Trouble::NotRun) {
            check.outcome = Outcome::NotRun;
        } else {
            filled.clock.uptime =
                static_cast<std::uint64_t>(kHalfMs.value());
        }
    }

    /// Every check passed and fresh again.
    // uses-cert: stamp GOLD 54C1-499C-4EF6-F1E4
    void mend()
    {
        filled.checks.front().outcome = Outcome::Passed;
        filled.clock.uptime = 0;
    }

    /// The hour the trial of the image shows at the instant.
    // uses-cert: stamp GOLD 1D7D-4FF9-4D85-8C6C
    [[nodiscard]] core::Delay<core::s> shownAt(
        core::Delay<core::ms> now) const
    {
        return boot::trialSnapshot(board.conditions.window,
                                   board.conditions.progress,
                                   test_time::at(now))
            .audio;
    }

    // uses-cert: stamp GOLD AC74-810E-7BCF-5FBE
    [[nodiscard]] std::size_t confirms() const
    {
        return board.log.countOf("control.confirm");
    }

    // uses-cert: stamp GOLD F6FF-3A92-DA1C-3C19
    [[nodiscard]] std::size_t rejects() const
    {
        return board.log.countOf("control.reject");
    }

    FakeSelfTest inner;
    diag_test::FilledRegistry filled;
    diag::SelfTestWithPeripherals source{inner, filled.registry};
    BootSide board;
    boot::ConfirmCycle cycle{
        boot::ConfirmSources{board.health, source, board.control,
                             board.conditions.conditions()},
        boot::kConfirmAnalogWindow};
};

}  // namespace diag_test
