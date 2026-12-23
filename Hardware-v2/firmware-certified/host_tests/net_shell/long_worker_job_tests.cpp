// uses-cert: stamp-file GOLD C052-20C0-624C-032D
/// @file
/// The background job in the slot of the long worker: it runs once, shares
/// the one slot with the long routes and answers nobody.

#include <gtest/gtest.h>

#include <expected>
#include <semaphore>
#include <thread>

#include "fake_timing_apis.hpp"
#include "fake_long_parts.hpp"
#include "net_shell/long_worker_task.hpp"

namespace {

using api::PortFailure;

/// The signal and the stop condition of a single pass, on the test thread.
// uses-cert: stamp GOLD 9418-4902-C462-C01B
class OnePass final : public net_shell::IWorkSignal,
                      public boot::IRunCondition {
public:
    /// Nothing to wake.
    // uses-cert: stamp GOLD D20E-7057-0919-8CC9
    void raise() override {}

    /// Ends the loop after this wait.
    // uses-cert: stamp GOLD BB9F-4159-33CD-18B6
    void wait() override { waited_ = true; }

    /// True until the pass has waited.
    // uses-cert: stamp GOLD C937-8D37-86CE-62CB
    [[nodiscard]] bool keepRunning() const override { return !waited_; }

    /// Allows one more pass.
    // uses-cert: stamp GOLD 488B-23A0-D68D-7D4F
    void rearm() noexcept { waited_ = false; }

private:
    bool waited_ = false;
};

/// Counts its runs and keeps what the slot answered while it ran.
// uses-cert: stamp GOLD D753-52C7-8814-7432
class CountedJob final : public net_shell::IBackgroundJob {
public:
    /// Runs so far.
    int runs = 0;

    /// Asked for this slot from inside the run, when set.
    net_shell::IJobSlot* askedWhileRunning = nullptr;

    /// Whether that question was refused.
    std::expected<void, PortFailure> answer{};

    /// Released by every run.
    std::counting_semaphore<> ran{0};

    /// Counts.
    // uses-cert: stamp GOLD A87C-BC53-56BD-DFC0
    void run() override
    {
        ++runs;
        if (askedWhileRunning != nullptr) {
            answer = askedWhileRunning->submitJob(*this);
        }
        ran.release();
    }
};

/// A worker with a held request and a long endpoint beside the job.
// uses-cert: stamp GOLD 5936-B1C2-C510-AB4D
class LongWorkerJob : public ::testing::Test {
protected:
    boot_shell_test::FakeEspTaskApi tasks;
    OnePass once;
    net_shell::LongWorkerTask worker{tasks, once, once};
    net_shell_test::FakeLongEndpoint endpoint;
    net_shell_test::FakeDeferringApi deferring;
    CountedJob job;

    /// One pass of the loop of the worker.
    // uses-cert: stamp GOLD E7B5-C05D-ED72-D1BD
    void pass()
    {
        once.rearm();
        worker.run();
    }

    /// A long work whose exchange is held.
    // uses-cert: stamp GOLD 6085-E021-ADE5-9291
    net_shell::LongWork routeWork(boot_shell::IDeferredExchange& exchange)
    {
        return net_shell::LongWork{endpoint, exchange, {}};
    }

    /// The exchange of one more held request.
    // uses-cert: stamp GOLD BD1D-527B-87D8-3648
    boot_shell::IDeferredExchange& held()
    {
        return deferring.held.emplace_back(released_,
                                           net_shell_test::Client::Connected);
    }

private:
    std::counting_semaphore<> released_{0};
};

// uses-cert: stamp GOLD 2325-D82E-F8AF-DDC4
TEST_F(LongWorkerJob, AJobRunsOnce)
{
    ASSERT_TRUE(worker.submitJob(job));

    pass();
    pass();

    EXPECT_EQ(job.runs, 1);
}

// uses-cert: stamp GOLD EF5C-2BA0-90AC-EF3B
TEST_F(LongWorkerJob, ARouteIsBusyWhileAJobIsPending)
{
    ASSERT_TRUE(worker.submitJob(job));

    const auto taken = worker.submit(routeWork(held()));

    ASSERT_FALSE(taken);
    EXPECT_EQ(taken.error(), PortFailure::Busy);
    EXPECT_EQ(deferring.held.front().releases, 0);
}

// uses-cert: stamp GOLD 75EB-2CC5-4812-173C
TEST_F(LongWorkerJob, AJobIsBusyWhileARouteIsPending)
{
    ASSERT_TRUE(worker.submit(routeWork(held())));

    const auto taken = worker.submitJob(job);

    ASSERT_FALSE(taken);
    EXPECT_EQ(taken.error(), PortFailure::Busy);
    pass();
    EXPECT_EQ(job.runs, 0);
}

// uses-cert: stamp GOLD AC2C-9EB2-F3B2-90EC
TEST_F(LongWorkerJob, TheSlotIsHeldWhileTheJobRuns)
{
    job.askedWhileRunning = &worker;
    ASSERT_TRUE(worker.submitJob(job));

    pass();

    ASSERT_FALSE(job.answer);
    EXPECT_EQ(job.answer.error(), PortFailure::Busy);
}

// uses-cert: stamp GOLD 197A-A312-4548-5610
TEST_F(LongWorkerJob, ARouteStillWorksAfterAJob)
{
    ASSERT_TRUE(worker.submitJob(job));
    pass();

    ASSERT_TRUE(worker.submit(routeWork(held())));
    pass();

    EXPECT_TRUE(deferring.held.front().answer);
    EXPECT_EQ(deferring.held.front().releases, 1);
    EXPECT_EQ(job.runs, 1);
}

// uses-cert: stamp GOLD 535E-21CE-CE50-A0B2
TEST_F(LongWorkerJob, ARunningWorkerTakesAJobFromAnotherThread)
{
    net_shell_test::StoppableRun run;
    net_shell_test::FakeWorkSignal signal;
    net_shell::LongWorkerTask running{tasks, signal, run};
    std::thread loop([&running] { running.run(); });

    const auto taken = running.submitJob(job);
    job.ran.acquire();
    run.stop();
    signal.raise();
    loop.join();

    EXPECT_TRUE(taken);
    EXPECT_EQ(job.runs, 1);
}

}  // namespace
