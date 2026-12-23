// uses-cert: stamp-file GOLD 1DF0-6321-C193-E690
/// @file
/// Host tests of the format off the services loop: the step only queues it,
/// the fs task runs it, and nothing waits for an erase meanwhile.

#include <future>
#include <thread>

#include <gtest/gtest.h>

#include "stepped_clock.hpp"
#include "command_key_for_tests.hpp"
#include "fake_file_io.hpp"
#include "fake_fs_job_queue.hpp"
#include "fake_fs_volume.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "storage/fs_service.hpp"
#include "storage/fs_task_constants.hpp"
#include "storage/fs_worker.hpp"
#include "storage_test_constants.hpp"

namespace {

using storage::FsJob;
using storage::FsRequestError;
using storage::FsState;
using storage_test::Content;
using storage_test::FsOp;

const platform::ExplicitCommand kPerson =
    platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Ble);

constexpr core::Instant<core::ms> kNow{core::Delay<core::ms>{0}};

/// The fakes under the service.
// uses-cert: stamp GOLD 2638-B1FF-3406-A5B4
struct Fakes {
    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage_test::Timing timing;
    storage_test::FakeFsJobQueue jobs;
};

/// A service with its worker, over a U3 that does not mount.
// uses-cert: stamp GOLD 4165-5852-4ED5-AFAB
struct Rig : Fakes {
    // uses-cert: stamp GOLD 1174-CE08-1966-363A
    Rig()
    {
        volume.mountResult =
            std::unexpected{platform::PlatformError::Driver};
        volume.duringFormat = [this] { volume.mountResult = {}; };
        service.start(storage::U3Probe::read(
            storage::parseJedecId(storage_test::kGd25q128Answer)));
    }

    /// Fails the first mount and accepts a person's format.
    // uses-cert: stamp GOLD A615-17C9-C319-9877
    void askForAFormat()
    {
        EXPECT_FALSE(service.step());
        volume.calls.clear();
        EXPECT_TRUE(service.requestFormat(kPerson));
    }

    /// One round of the fs task.
    // uses-cert: stamp GOLD 60FF-F385-5C25-89BE
    void work()
    {
        storage::FsWorker{jobs, service}.tick(kNow);
    }

    storage::FsMount mount{volume};
    storage::FileStore files{io, volume};
    storage::FsService service{{.mount = mount, .files = files,
                                .volume = volume, .io = io, .ota = ota,
                                .jobs = jobs,
                                .timing = timing.recorder}};
};

// uses-cert: stamp GOLD CF1F-2198-6CAF-B9DA
TEST(FsFormatOffTheLoop, TheStepQueuesACommandedFormatAndErasesNothing)
{
    Rig rig;
    rig.askForAFormat();
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.jobs.size(), 1U);
    EXPECT_EQ(rig.service.snapshot().state, FsState::Formatting);
}

// uses-cert: stamp GOLD 5AAA-FD73-4682-EBBC
TEST(FsFormatOffTheLoop, TheStepQueuesTheFormatOfABlankPart)
{
    Rig rig;
    rig.volume.look.result = storage::FsContent::Blank;
    EXPECT_TRUE(rig.service.step());
    ASSERT_EQ(rig.volume.calls.size(), 1U);
    EXPECT_EQ(rig.volume.calls.front().op, FsOp::Mount);
    EXPECT_EQ(rig.service.snapshot().state, FsState::Formatting);
    rig.work();
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
    EXPECT_EQ(rig.io.cleanups, 1);
}

// uses-cert: stamp GOLD E5E9-FFCC-C811-9F47
TEST(FsFormatOffTheLoop, FurtherStepsAndRequestsAddNoSecondJob)
{
    Rig rig;
    rig.askForAFormat();
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.service.step());
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::AlreadyRunning);
    EXPECT_EQ(rig.jobs.size(), 1U);
}

// uses-cert: stamp GOLD 0D92-D94D-B7BF-72AC
TEST(FsFormatOffTheLoop, TheWorkerWaitsOnTheQueueAndRunsTheJob)
{
    Rig rig;
    rig.work();
    EXPECT_TRUE(rig.volume.calls.empty());
    rig.askForAFormat();
    EXPECT_TRUE(rig.service.step());
    rig.work();
    ASSERT_EQ(rig.volume.calls.size(), 2U);
    EXPECT_EQ(rig.volume.calls.front().op, FsOp::Format);
    EXPECT_EQ(rig.jobs.waits.back(), storage::kFsQueueWait);
    EXPECT_TRUE(rig.service.step());
    EXPECT_EQ(rig.volume.calls.size(), 2U);
}

// uses-cert: stamp GOLD 9D41-6080-77DA-6ED3
TEST(FsFormatOffTheLoop, ARefusedJobIsOfferedAgainAtTheNextStep)
{
    Rig rig;
    rig.askForAFormat();
    rig.jobs.pushResult = std::unexpected{platform::PlatformError::Busy};
    EXPECT_FALSE(rig.service.step());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Unavailable);
    rig.jobs.pushResult = {};
    EXPECT_TRUE(rig.service.step());
    EXPECT_EQ(rig.jobs.size(), 1U);
}

// uses-cert: stamp GOLD 2C21-117F-97B3-4202
TEST(FsFormatOffTheLoop, ARefusedBlankJobIsOfferedAgainToo)
{
    Rig rig;
    rig.volume.look.result = storage::FsContent::Blank;
    rig.jobs.pushResult = std::unexpected{platform::PlatformError::Busy};
    EXPECT_FALSE(rig.service.step());
    rig.jobs.pushResult = {};
    EXPECT_TRUE(rig.service.step());
    EXPECT_EQ(rig.jobs.size(), 1U);
}

/// The calls the services loop and a user of files make during a format.
// uses-cert: stamp GOLD 55F7-D760-C994-5EA2
void expectNoWait(Rig& rig)
{
    const auto name = storage::FileName::make("a").value();
    Content out(storage_test::kSmallFile);
    EXPECT_TRUE(rig.service.step());
    EXPECT_FALSE(rig.service.read(name, out));
    EXPECT_FALSE(rig.service.replace(name, out));
    EXPECT_FALSE(rig.service.remove(name));
    EXPECT_EQ(rig.service.snapshot().state, FsState::Formatting);
}

// uses-cert: stamp GOLD 1D69-5DBB-4366-4699
TEST(FsFormatOffTheLoop, NothingWaitsWhileTheTaskErases)
{
    Rig rig;
    rig.askForAFormat();
    EXPECT_TRUE(rig.service.step());
    std::promise<void> erasing;
    std::promise<void> released;
    rig.volume.duringFormat = [&] {
        rig.volume.mountResult = {};
        erasing.set_value();
        released.get_future().wait();
    };
    std::thread task{[&rig] { rig.work(); }};
    erasing.get_future().wait();
    expectNoWait(rig);
    released.set_value();
    task.join();
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

}  // namespace
