// uses-cert: stamp-file GOLD 7213-9CF7-19BA-7F3E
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
// uses-cert: stamp GOLD 1A1E-AAE8-11E5-C2ED
class OnePass final : public net_shell::IWorkSignal,
                      public boot::IRunCondition {
public:
    /// Nothing to wake.
    // uses-cert: stamp GOLD A0C5-E498-2161-820C
    void raise() override {}

    /// Ends the loop after this wait.
    // uses-cert: stamp GOLD ABFC-0F1E-6E32-45F3
    void wait() override { waited_ = true; }

    /// True until the pass has waited.
    // uses-cert: stamp GOLD C4C3-985D-AD32-37BD
    [[nodiscard]] bool keepRunning() const override { return !waited_; }

    /// Allows one more pass.
    // uses-cert: stamp GOLD 933A-1224-E96D-210B
    void rearm() noexcept { waited_ = false; }

private:
    bool waited_ = false;
};

/// Counts its runs and keeps what the slot answered while it ran.
// uses-cert: stamp GOLD 356B-7BD1-64FA-EC93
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
    // uses-cert: stamp GOLD 76C8-B059-B6F2-CEEF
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
// uses-cert: stamp GOLD 59A7-2F9C-6093-14FC
class LongWorkerJob : public ::testing::Test {
protected:
    boot_shell_test::FakeEspTaskApi tasks;
    OnePass once;
    net_shell::LongWorkerTask worker{tasks, once, once};
    net_shell_test::FakeLongEndpoint endpoint;
    net_shell_test::FakeDeferringApi deferring;
    CountedJob job;

    /// One pass of the loop of the worker.
    // uses-cert: stamp GOLD 67CA-ACB9-4851-FFF6
    void pass()
    {
        once.rearm();
        worker.run();
    }

    /// A long work whose exchange is held.
    // uses-cert: stamp GOLD 9DFB-F755-CD5A-140B
    net_shell::LongWork routeWork(boot_shell::IDeferredExchange& exchange)
    {
        return net_shell::LongWork{endpoint, exchange, {}};
    }

    /// The exchange of one more held request.
    // uses-cert: stamp GOLD D878-DF9C-5FAC-A00F
    boot_shell::IDeferredExchange& held()
    {
        return deferring.held.emplace_back(released_,
                                           net_shell_test::Client::Connected);
    }

private:
    std::counting_semaphore<> released_{0};
};

// uses-cert: stamp GOLD 0CBD-E344-A677-72E6
TEST_F(LongWorkerJob, AJobRunsOnce)
{
    ASSERT_TRUE(worker.submitJob(job));

    pass();
    pass();

    EXPECT_EQ(job.runs, 1);
}

// uses-cert: stamp GOLD 2970-5EB7-C1E0-729D
TEST_F(LongWorkerJob, ARouteIsBusyWhileAJobIsPending)
{
    ASSERT_TRUE(worker.submitJob(job));

    const auto taken = worker.submit(routeWork(held()));

    ASSERT_FALSE(taken);
    EXPECT_EQ(taken.error(), PortFailure::Busy);
    EXPECT_EQ(deferring.held.front().releases, 0);
}

// uses-cert: stamp GOLD AA91-51CB-9783-E9D7
TEST_F(LongWorkerJob, AJobIsBusyWhileARouteIsPending)
{
    ASSERT_TRUE(worker.submit(routeWork(held())));

    const auto taken = worker.submitJob(job);

    ASSERT_FALSE(taken);
    EXPECT_EQ(taken.error(), PortFailure::Busy);
    pass();
    EXPECT_EQ(job.runs, 0);
}

// uses-cert: stamp GOLD 0EE5-D970-B862-AC16
TEST_F(LongWorkerJob, TheSlotIsHeldWhileTheJobRuns)
{
    job.askedWhileRunning = &worker;
    ASSERT_TRUE(worker.submitJob(job));

    pass();

    ASSERT_FALSE(job.answer);
    EXPECT_EQ(job.answer.error(), PortFailure::Busy);
}

// uses-cert: stamp GOLD 5D78-9F68-77D5-495B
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

// uses-cert: stamp GOLD E5B5-A6D5-DC2F-B364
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
