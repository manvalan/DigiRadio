// uses-cert: stamp-file GOLD AC38-2AEE-103D-C7B0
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
// uses-cert: stamp GOLD CB15-4B08-F954-CA94
struct PendingBench : dsp::test::TaskBench {
    // uses-cert: stamp GOLD 33C1-C31D-BEE7-76D5
    PendingBench()
    {
        EXPECT_TRUE(
            registry.add(diag::PeripheralCheck::Dsp, check).has_value());
    }

    /// One period of the task.
    // uses-cert: stamp GOLD 754C-5466-B948-750D
    void period()
    {
        board.clock.advance(dsp::kDspServicePeriod);
        task.tick();
    }

    /// Ticks until the watch has read the core this many times over.
    // uses-cert: stamp GOLD 6AA7-5DFF-E8F9-2EC1
    void watchCore()
    {
        for (int look = 0; look < dsp::kCoreCheckStrikes; ++look) {
            board.clock.advance(dsp::kCoreCheckPeriod);
            task.tick();
        }
    }

    /// What the registry says of the DSP now.
    // uses-cert: stamp GOLD 7AC3-89AD-DD29-5EF1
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
// uses-cert: stamp GOLD ECB4-5A6F-EAB1-DD33
struct CheckBench : PendingBench {
    // uses-cert: stamp GOLD F248-EE30-8E49-9DA0
    CheckBench()
    {
        check.watch();
    }
};

/// The words of a passed check: "ok" and which program the firmware holds.
// uses-cert: stamp GOLD AE1E-714D-165A-153F
std::string runningDetail()
{
    return std::string{diag::kOkDetail} + " prog="
        + std::string{dsp::kImageV6Sha256.substr(0, test::kShownHashDigits)};
}

/// Outcome and words of a reading.
// uses-cert: stamp GOLD 44E6-8D17-5197-4352
void expectReading(const diag::Reading& reading, Outcome outcome,
                   std::string_view detail)
{
    EXPECT_EQ(reading.outcome, outcome);
    EXPECT_EQ(std::string_view{reading.detail.data()}, detail);
}

// uses-cert: stamp GOLD 310D-1D38-20AB-130B
TEST(DspDiagCheck, IsNotRunStartingWhenRegisteredBeforeTheStart)
{
    PendingBench bench;
    expectReading(bench.reading(), Outcome::NotRun, kDspStartingDetail);
    bench.board.power.switchOff();
    bench.period();
    expectReading(bench.reading(), Outcome::NotRun, kDspStartingDetail);
}

// uses-cert: stamp GOLD 372A-D60E-793A-9AF3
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

// uses-cert: stamp GOLD B1B8-A27F-F84E-D6D6
TEST(DspDiagCheck, DoesNotRunBeforeTheFirstStatus)
{
    CheckBench bench;
    expectReading(bench.reading(), Outcome::NotRun, kDspStartingDetail);
}

// uses-cert: stamp GOLD E6DA-E625-E358-B56D
TEST(DspDiagCheck, DoesNotRunWhileRunningWithTheCoreNotYetSeen)
{
    CheckBench bench;
    dsp::DspSnapshot status;
    status.state = dsp::DspState::Running;
    ASSERT_EQ(status.core.seen, dsp::CoreSeen::Unknown);
    bench.snapshot.publish(status);
    expectReading(bench.reading(), Outcome::NotRun, kDspStartingDetail);
}

/// Publishes a running program whose optical output is as given.
// uses-cert: stamp GOLD 27BA-8E6E-6AB5-EF22
void publishRunningWith(
    dsp::AudioSnapshot& snapshot, dsp::mixer::OpticalState optical)
{
    dsp::DspSnapshot status;
    status.state = dsp::DspState::Running;
    status.core.seen = dsp::CoreSeen::Running;
    status.audio = dsp::AudioSettings{};
    snapshot.publish(status);
    snapshot.publishOptical(optical);
}

/// An optical transmitter that did not confirm is told beside the pass.
// uses-cert: stamp GOLD 595D-F7B2-168F-1D1D
TEST(DspDiagCheck, TellsAnOpticalOutputInDoubt)
{
    CheckBench bench;
    publishRunningWith(bench.snapshot, dsp::mixer::OpticalState::Unknown);
    expectReading(bench.reading(), Outcome::Passed,
                  runningDetail() + " optical=unknown");
}

/// An optical output wanted on that was refused is told beside the pass.
// uses-cert: stamp GOLD 8007-5D83-54C0-BF53
TEST(DspDiagCheck, TellsARefusedOpticalOutput)
{
    CheckBench bench;
    publishRunningWith(bench.snapshot, dsp::mixer::OpticalState::Refused);
    expectReading(bench.reading(), Outcome::Passed,
                  runningDetail() + " optical=refused");
}

/// A confirmed one is not told.
// uses-cert: stamp GOLD A6BC-4623-1FC4-C621
TEST(DspDiagCheck, SaysNothingOfAConfirmedOpticalOutput)
{
    CheckBench bench;
    publishRunningWith(bench.snapshot, dsp::mixer::OpticalState::Off);
    expectReading(bench.reading(), Outcome::Passed, runningDetail());
}

// uses-cert: stamp GOLD 26EA-39A2-DC9F-878B
TEST(DspDiagCheck, PassesOnceTheProgramRuns)
{
    CheckBench bench;
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, runningDetail());
}

// uses-cert: stamp GOLD C724-E34E-8B9A-EDE0
TEST(DspDiagCheck, DoesNotRunAsSoonAsTheSupplyGoes)
{
    CheckBench bench;
    bench.period();
    bench.board.power.switchOff();
    expectReading(bench.reading(), Outcome::NotRun, kDspAnalogOffDetail);
    bench.period();
    expectReading(bench.reading(), Outcome::NotRun, kDspAnalogOffDetail);
}

// uses-cert: stamp GOLD 0042-F3E2-9127-1D95
TEST(DspDiagCheck, FailsWithTheCauseOfAFailedStart)
{
    CheckBench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.period();
    expectReading(bench.reading(), Outcome::Failed,
                  "pll_no_lock status=---- pll=0x0000");
}

/// The detail tells the words the chip gave, for the next run on a board.
// uses-cert: stamp GOLD B0C6-5B69-7D2B-3DDD
TEST(DspDiagCheck, TellsTheWordsOfAStartWithAnIdleCore)
{
    CheckBench bench;
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore);
    bench.period();
    expectReading(bench.reading(), Outcome::Failed,
                  "core_not_running status=0x0002 pll=0x0001");
}

// uses-cert: stamp GOLD 2FCA-9984-59F6-8AB2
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

// uses-cert: stamp GOLD E76A-5A25-675B-7227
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

// uses-cert: stamp GOLD F7F9-8544-BE7A-A120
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

// uses-cert: stamp GOLD A7B2-5562-A6C6-2647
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

// uses-cert: stamp GOLD 5DB5-C3B6-7ED1-D3F1
TEST(DspDiagCheck, DoesNotRunWhileTheChipIsLent)
{
    CheckBench bench;
    bench.period();
    ASSERT_TRUE(bench.service.beginMaintenance().has_value());
    bench.period();
    expectReading(bench.reading(), Outcome::NotRun, kDspMaintenanceDetail);
}

// uses-cert: stamp GOLD 1458-A112-3095-2DBE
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

// uses-cert: stamp GOLD 50D6-F737-55B2-5068
TEST(DspDiagCheck, GoesStaleWhenTheTaskStops)
{
    CheckBench bench;
    bench.period();
    const std::chrono::milliseconds limit{diag::kLiveMaxAgeMs};
    bench.board.clock.advance(limit + dsp::kDspServicePeriod);
    expectReading(bench.reading(), Outcome::NotRun, diag::kStaleDetail);
}

// uses-cert: stamp GOLD 0358-D3B7-2657-04BB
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

// uses-cert: stamp GOLD 4265-E368-9DB8-436E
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
