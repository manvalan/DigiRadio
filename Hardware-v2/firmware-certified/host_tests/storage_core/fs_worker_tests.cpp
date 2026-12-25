// uses-cert: stamp-file GOLD 036F-744C-237E-A54C
/// @file
/// Host tests of the format off the services loop: the step only queues it,
/// the fs task runs it, and nothing waits for an erase meanwhile.

#include <future>
#include <thread>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "fake_file_io.hpp"
#include "fake_fs_job_queue.hpp"
#include "fake_fs_volume.hpp"
#include "fake_format_window.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "service_layers.hpp"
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

/// A service with its worker, over a U3 that does not mount.
// uses-cert: stamp GOLD 1C3B-FA2A-A0D0-F8A7
struct Rig {
    // uses-cert: stamp GOLD ABAD-786E-CB6C-1581
    Rig()
    {
        volume.mountResult =
            std::unexpected{platform::PlatformError::Driver};
        volume.duringFormat = [this] { volume.mountResult = {}; };
        service.start(storage::U3Probe::read(
            storage::parseJedecId(storage_test::kGd25q128Answer)));
    }

    /// Fails the first mount and accepts a person's format.
    // uses-cert: stamp GOLD 36FA-0028-7E7F-9F0A
    void askForAFormat()
    {
        EXPECT_FALSE(service.step());
        volume.calls.clear();
        EXPECT_TRUE(service.requestFormat(kPerson));
    }

    /// One round of the fs task.
    // uses-cert: stamp GOLD 48D4-7B46-C675-9E3F
    void work()
    {
        storage::FsWorker{jobs, service}.tick(kNow);
    }

    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage_test::FakeFormatWindow window;
    storage_test::FakeFsJobQueue jobs;
    storage_test::ServiceLayers layers{volume, io};
    storage::FsService service{
        {.mount = layers.mount, .files = layers.files,
         .volume = volume, .io = io,
         .guards = {.ota = ota, .window = window}, .jobs = jobs,
         .access = layers.access}};
};

// uses-cert: stamp GOLD A573-50AF-D9AE-4FB9
TEST(FsFormatOffTheLoop, TheStepQueuesACommandedFormatAndErasesNothing)
{
    Rig rig;
    rig.askForAFormat();
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.jobs.size(), 1U);
    EXPECT_EQ(rig.service.snapshot().state, FsState::Formatting);
}

// uses-cert: stamp GOLD 2214-C4A4-3CC1-EF22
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

// uses-cert: stamp GOLD D916-966D-EAD6-F9A5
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

// uses-cert: stamp GOLD 6E32-FD13-A71C-8C7E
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

// uses-cert: stamp GOLD 6A38-7ED7-7DB6-D399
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

// uses-cert: stamp GOLD F004-ACDE-3928-02CF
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
// uses-cert: stamp GOLD A2B6-0A9B-8C17-560F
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

// uses-cert: stamp GOLD 3100-C9EC-AFB9-7F53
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
