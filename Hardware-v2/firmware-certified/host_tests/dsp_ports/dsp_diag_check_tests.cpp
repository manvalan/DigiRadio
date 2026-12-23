// uses-cert: stamp-file GOLD 244A-BE00-5AE0-CEA5
/// @file
/// Host tests of the diag check of the DSP, over the real task tick and the
/// real registry.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <thread>

#include "../diag_core/diag_fakes.hpp"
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

// uses-cert: stamp GOLD ED84-A9A7-2F55-3177
TEST(DspDiagCheck, PassesOnceTheProgramRuns)
{
    CheckBench bench;
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, diag::kOkDetail);
}

/// A level that could not be written is named, on a DSP that still passes.
// uses-cert: stamp GOLD F4B3-4C94-598E-0930
TEST(DspDiagCheck, NamesAStaleEnhancementWhilePassing)
{
    CheckBench bench;
    dsp::DspSnapshot status;
    status.state = dsp::DspState::Running;
    status.core.seen = dsp::CoreSeen::Running;
    status.enhancements = dsp::EnhancementLevels{
        dsp::EnhanceLevel::make(0).value(),
        dsp::EnhanceLevel::make(0).value(), dsp::DspError::Spi};
    bench.snapshot.publish(status);
    expectReading(bench.reading(), Outcome::Passed,
                  kDspStaleEnhancementDetail);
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

// uses-cert: stamp GOLD B7E3-3A23-2DC4-D7D6
TEST(DspDiagCheck, FailsWithTheCauseOfAFailedStart)
{
    CheckBench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.period();
    expectReading(bench.reading(), Outcome::Failed, "pll_no_lock");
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

// uses-cert: stamp GOLD 5C5C-FA71-3457-49E7
TEST(DspDiagCheck, FailsWhileTheCoreIsNotSeenAndPassesWhenItIsBack)
{
    CheckBench bench;
    bench.period();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    bench.period();
    bench.board.clock.advance(dsp::kCoreCheckPeriod);
    bench.task.tick();
    expectReading(bench.reading(), Outcome::Failed, "core_not_running");
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, diag::kOkDetail);
}

// uses-cert: stamp GOLD 6A0E-F09C-2321-FA69
TEST(DspDiagCheck, FailsOnALostCoreUntilANewStartSucceeds)
{
    CheckBench bench;
    bench.period();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    bench.period();
    bench.watchCore();
    expectReading(bench.reading(), Outcome::Failed, "core_not_running");
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
    bench.board.power.switchOff();
    bench.period();
    bench.board.power.switchOn();
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, diag::kOkDetail);
}

// uses-cert: stamp GOLD 36B3-C345-F5D2-483B
TEST(DspDiagCheck, FailsWhileTheChipHoldsAForeignProgram)
{
    CheckBench bench;
    bench.period();
    bench.origin.markForeign();
    bench.period();
    expectReading(bench.reading(), Outcome::Failed, "foreign_program");
    bench.origin.firmwareLoaded();
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, diag::kOkDetail);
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
