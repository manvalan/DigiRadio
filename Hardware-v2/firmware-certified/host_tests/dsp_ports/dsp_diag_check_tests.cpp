// uses-cert: stamp-file GOLD 86B1-212E-E293-D8D7
/// @file
/// Host tests of the diag check of the DSP, over the real task tick and the
/// real registry.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <thread>

#include "../diag_core/diag_fakes.hpp"
#include "dsp/dsp_image_constants.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp_ports/dsp_diag_check.hpp"
#include "dsp_ports/dsp_diag_constants.hpp"
#include "dsp_ports_test_constants.hpp"
#include "dsp_test_constants.hpp"
#include "task_bench.hpp"

namespace dsp_ports {
namespace {

using diag::Outcome;

/// The DSP task on fake hardware, its check registered before any start.
// uses-cert: stamp GOLD 5DBA-4C4B-447A-5563
struct PendingBench : dsp::test::TaskBench {
    // uses-cert: stamp GOLD DB6E-2EC6-C011-C018
    PendingBench()
    {
        EXPECT_TRUE(
            registry.add(diag::PeripheralCheck::Dsp, check).has_value());
    }

    /// One period of the task.
    // uses-cert: stamp GOLD 3424-F92B-6198-5F38
    void period()
    {
        board.clock.advance(dsp::kDspServicePeriod);
        task.tick();
    }

    /// Ticks until the watch has read the core this many times over.
    // uses-cert: stamp GOLD ECD7-B915-F8AF-4286
    void watchCore()
    {
        for (int look = 0; look < dsp::kCoreCheckStrikes; ++look) {
            board.clock.advance(dsp::kCoreCheckPeriod);
            task.tick();
        }
    }

    /// What the registry says of the DSP now.
    // uses-cert: stamp GOLD F57A-8646-EFD7-27CE
    diag::Reading reading()
    {
        uptime.uptime = static_cast<std::uint64_t>(
            board.clock.now().sinceBoot().count());
        return registry.reading(diag::PeripheralCheck::Dsp);
    }

    diag_test::FakeClock uptime;
    diag::DiagRegistry registry{uptime, diag_test::allExpected()};
    DspDiagCheck check{snapshot, board.power};
};

/// The same bench once the start of the DSP has handed over to the task.
// uses-cert: stamp GOLD D7EA-AADA-A23C-5727
struct CheckBench : PendingBench {
    // uses-cert: stamp GOLD 4377-16AB-4A0E-B930
    CheckBench()
    {
        check.watch();
    }
};

/// The words of a passed check: "ok" and which program the firmware holds.
// uses-cert: stamp GOLD 2016-5289-DA30-BA3E
std::string runningDetail()
{
    return std::string{diag::kOkDetail} + " prog="
        + std::string{dsp::kImageV5Sha256.substr(0, test::kShownHashDigits)};
}

/// Outcome and words of a reading.
// uses-cert: stamp GOLD C389-48EC-29CA-CACD
void expectReading(const diag::Reading& reading, Outcome outcome,
                   std::string_view detail)
{
    EXPECT_EQ(reading.outcome, outcome);
    EXPECT_EQ(std::string_view{reading.detail.data()}, detail);
}

// uses-cert: stamp GOLD 8B18-0FD9-9785-8FE7
TEST(DspDiagCheck, IsNotRunStartingWhenRegisteredBeforeTheStart)
{
    PendingBench bench;
    expectReading(bench.reading(), Outcome::NotRun, kDspStartingDetail);
    bench.board.power.switchOff();
    bench.period();
    expectReading(bench.reading(), Outcome::NotRun, kDspStartingDetail);
}

// uses-cert: stamp GOLD 0661-69CA-D14E-DC28
TEST(DspDiagCheck, FailsOnABadProgramOnTheRegisteredCheck)
{
    PendingBench bench;
    bench.board.clock.advance(dsp::kDspServicePeriod);
    bench.check.reportBadProgram(bench.board.clock.now());
    expectReading(bench.reading(), Outcome::Failed, kDspBadProgramDetail);
    EXPECT_EQ(bench.registry.ageMs(diag::PeripheralCheck::Dsp), 0U);
    const std::chrono::milliseconds limit{diag::kLiveMaxAgeMs};
    bench.board.clock.advance(limit + dsp::kDspServicePeriod);
    expectReading(bench.reading(), Outcome::Failed, kDspBadProgramDetail);
}

// uses-cert: stamp GOLD B32D-A9A2-72F2-9C3B
TEST(DspDiagCheck, DoesNotRunBeforeTheFirstStatus)
{
    CheckBench bench;
    expectReading(bench.reading(), Outcome::NotRun, kDspStartingDetail);
}

// uses-cert: stamp GOLD D3C2-4B81-0278-1287
TEST(DspDiagCheck, DoesNotRunWhileRunningWithTheCoreNotYetSeen)
{
    CheckBench bench;
    dsp::DspSnapshot status;
    status.state = dsp::DspState::Running;
    ASSERT_EQ(status.core.seen, dsp::CoreSeen::Unknown);
    bench.snapshot.publish(status);
    expectReading(bench.reading(), Outcome::NotRun, kDspStartingDetail);
}

// uses-cert: stamp GOLD F467-0EB3-EEA9-7268
TEST(DspDiagCheck, PassesOnceTheProgramRuns)
{
    CheckBench bench;
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, runningDetail());
}

// uses-cert: stamp GOLD 83CC-CC54-C693-2C12
TEST(DspDiagCheck, DoesNotRunAsSoonAsTheSupplyGoes)
{
    CheckBench bench;
    bench.period();
    bench.board.power.switchOff();
    expectReading(bench.reading(), Outcome::NotRun, kDspAnalogOffDetail);
    bench.period();
    expectReading(bench.reading(), Outcome::NotRun, kDspAnalogOffDetail);
}

// uses-cert: stamp GOLD 7A94-4A02-5513-6C4A
TEST(DspDiagCheck, FailsWithTheCauseOfAFailedStart)
{
    CheckBench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.period();
    expectReading(bench.reading(), Outcome::Failed,
                  "pll_no_lock status=---- pll=0x0000");
}

/// The detail tells the words the chip gave, for the next run on a board.
// uses-cert: stamp GOLD C925-17DA-50B1-5812
TEST(DspDiagCheck, TellsTheWordsOfAStartWithAnIdleCore)
{
    CheckBench bench;
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore);
    bench.period();
    expectReading(bench.reading(), Outcome::Failed,
                  "core_not_running status=0x0002 pll=0x0001");
}

// uses-cert: stamp GOLD F199-C23F-C0D0-0B9D
TEST(DspDiagCheck, NamesEveryCauseOfAFailedState)
{
    CheckBench bench;
    for (std::size_t at = 0; at < kDspErrorDetails.size(); ++at) {
        dsp::DspSnapshot status;
        status.state = dsp::DspState::Failed;
        status.lastError = static_cast<dsp::DspError>(at);
        bench.snapshot.publish(status);
        expectReading(bench.reading(), Outcome::Failed,
                      kDspErrorDetails[at]);
    }
}

// uses-cert: stamp GOLD B1C6-BAB1-EEE1-69C9
TEST(DspDiagCheck, FailsWhileTheCoreIsNotSeenAndPassesWhenItIsBack)
{
    CheckBench bench;
    bench.period();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    bench.period();
    bench.board.clock.advance(dsp::kCoreCheckPeriod);
    bench.task.tick();
    expectReading(bench.reading(), Outcome::Failed,
                  "core_not_running status=0x0000 pll=0x0001");
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, runningDetail());
}

// uses-cert: stamp GOLD E546-7E45-C928-36F5
TEST(DspDiagCheck, FailsOnALostCoreUntilANewStartSucceeds)
{
    CheckBench bench;
    bench.period();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    bench.period();
    bench.watchCore();
    expectReading(bench.reading(), Outcome::Failed,
                  "core_not_running status=0x0000 pll=0x0001");
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
    bench.board.power.switchOff();
    bench.period();
    bench.board.power.switchOn();
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, runningDetail());
}

// uses-cert: stamp GOLD D4FB-A2D0-4C77-4392
TEST(DspDiagCheck, FailsWhileTheChipHoldsAForeignProgram)
{
    CheckBench bench;
    bench.period();
    bench.origin.markForeign();
    bench.period();
    expectReading(bench.reading(), Outcome::Failed, "foreign_program");
    bench.origin.firmwareLoaded();
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, runningDetail());
}

// uses-cert: stamp GOLD 9163-FA1F-0840-C63A
TEST(DspDiagCheck, DoesNotRunWhileTheChipIsLent)
{
    CheckBench bench;
    bench.period();
    ASSERT_TRUE(bench.service.beginMaintenance().has_value());
    bench.period();
    expectReading(bench.reading(), Outcome::NotRun, kDspMaintenanceDetail);
}

// uses-cert: stamp GOLD CCE3-C2C6-4EF3-E026
TEST(DspDiagCheck, StaysFreshAsLongAsTheTaskTicks)
{
    CheckBench bench;
    const std::chrono::milliseconds limit{diag::kLiveMaxAgeMs};
    const auto periods = 2 * (limit / dsp::kDspServicePeriod);
    for (long at = 0; at < periods; ++at) {
        bench.period();
        ASSERT_EQ(bench.reading().outcome, Outcome::Passed);
    }
}

// uses-cert: stamp GOLD 2133-C65B-43FD-BC1F
TEST(DspDiagCheck, GoesStaleWhenTheTaskStops)
{
    CheckBench bench;
    bench.period();
    const std::chrono::milliseconds limit{diag::kLiveMaxAgeMs};
    bench.board.clock.advance(limit + dsp::kDspServicePeriod);
    expectReading(bench.reading(), Outcome::NotRun, diag::kStaleDetail);
}

// uses-cert: stamp GOLD B283-953A-D908-46AE
TEST(DspDiagCheck, IsReadByAnotherTaskWhileTheStartHandsOver)
{
    PendingBench bench;
    bench.period();
    std::thread reader{[&bench] {
        for (int look = 0; look < test::kConcurrentReads; ++look) {
            EXPECT_NE(bench.check.read().outcome, Outcome::Failed);
        }
    }};
    bench.check.watch();
    for (int tick = 0; tick < test::kConcurrentReads; ++tick) {
        bench.period();
    }
    reader.join();
}

// uses-cert: stamp GOLD 61EF-765F-6CDA-38B4
TEST(DspDiagCheck, IsReadByAnotherTaskWhileTheTaskPublishes)
{
    CheckBench bench;
    bench.period();
    std::thread reader{[&bench] {
        for (int look = 0; look < test::kConcurrentReads; ++look) {
            EXPECT_EQ(bench.check.read().outcome, Outcome::Passed);
        }
    }};
    for (int tick = 0; tick < test::kConcurrentReads; ++tick) {
        bench.period();
    }
    reader.join();
}

}  // namespace
}  // namespace dsp_ports
