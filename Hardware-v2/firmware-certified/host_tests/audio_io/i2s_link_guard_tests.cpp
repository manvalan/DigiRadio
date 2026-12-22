// uses-cert: stamp-file GOLD D021-86EB-F276-C040
/// @file
/// Host tests of the I2S link used by several threads.

#include <array>
#include <future>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "aio/i2s_link.hpp"
#include "audio_io_test_constants.hpp"
#include "i2s_link_rig.hpp"

namespace {

using aio::I2sError;
using aio_test::LinkRig;
using Calls = std::vector<std::string>;
using Frames = std::array<aio::PcmFrame, aio_test::kBufferFrames>;
using Written = std::future<aio::I2sResult<aio::FrameCount>>;

/// A write that stays inside the driver until release().
// uses-cert: stamp GOLD A3E9-CB74-262A-7D02
class HeldWrite {
public:
    /// Opens the link and returns once its write is in the driver.
    // uses-cert: stamp GOLD 0B9A-AA11-ABDA-0BC7
    explicit HeldWrite(LinkRig& rig)
    {
        EXPECT_TRUE(rig.link.start().has_value());
        rig.api.onTransfer = [this] {
            entered_.set_value();
            released_.get_future().wait();
        };
        write_ = std::async(std::launch::async, [&rig] {
            return rig.link.write(Frames{});
        });
        entered_.get_future().wait();
    }

    /// Lets the driver return and expects the write to succeed.
    // uses-cert: stamp GOLD E3B6-83E9-C8D7-1AC7
    void release()
    {
        released_.set_value();
        EXPECT_TRUE(write_.get().has_value());
    }

private:
    std::promise<void> entered_;
    std::promise<void> released_;
    Written write_;
};

/// Writes until one is answered while the first is still held. A write that
/// came before the change was announced queues, and is kept to be joined.
// uses-cert: stamp GOLD 3E36-E267-CD55-257D
aio::I2sResult<aio::FrameCount> firstAnswer(
    LinkRig& rig, std::vector<Written>& queued)
{
    while (true) {
        queued.push_back(std::async(std::launch::async, [&rig] {
            return rig.link.write(Frames{});
        }));
        const auto status = queued.back().wait_for(aio_test::kAnswerWait);
        if (status == std::future_status::ready) {
            return queued.back().get();
        }
    }
}

/// Starts and stops the link over and over.
// uses-cert: stamp GOLD 4A03-810C-D621-5D99
void toggle(LinkRig& rig)
{
    for (int round = 0; round < aio_test::kRaceRounds; ++round) {
        static_cast<void>(rig.link.start());
        static_cast<void>(rig.link.stop());
    }
}

/// Moves frames and looks at the state over and over.
// uses-cert: stamp GOLD 37E0-97D8-B94D-8CBF
void stream(LinkRig& rig)
{
    Frames buffer{};
    for (int round = 0; round < aio_test::kRaceRounds; ++round) {
        static_cast<void>(rig.link.write(buffer));
        static_cast<void>(rig.link.read(buffer));
        static_cast<void>(rig.link.state());
    }
}

}  // namespace

// uses-cert: stamp GOLD 1472-D401-506B-CADC
TEST(I2sLinkGuard, StopWaitsForOneTransferAndLaterOnesAreBusy)
{
    LinkRig rig;
    HeldWrite held{rig};
    auto stopped = std::async(std::launch::async, [&rig] {
        return rig.link.stop();
    });
    std::vector<Written> queued;
    const auto refused = firstAnswer(rig, queued);
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), I2sError::Busy);
    EXPECT_EQ(rig.api.calls, (Calls{"open", "write"}));
    held.release();
    EXPECT_TRUE(stopped.get().has_value());
    EXPECT_EQ(rig.api.calls, (Calls{"open", "write", "close"}));
}

// uses-cert: stamp GOLD 3237-653E-4641-2EFC
TEST(I2sLinkGuard, ThreadsStartingStoppingAndStreamingDoNotRace)
{
    LinkRig rig;
    std::thread toggling{toggle, std::ref(rig)};
    std::thread streaming{stream, std::ref(rig)};
    toggle(rig);
    toggling.join();
    streaming.join();
    EXPECT_EQ(rig.link.state(), aio::I2sLinkState::Parked);
}
