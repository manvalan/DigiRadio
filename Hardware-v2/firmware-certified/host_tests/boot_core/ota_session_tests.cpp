// uses-cert: stamp-file GOLD 14DF-09F9-99FA-35C9
/// @file
/// Host tests of the OTA session, run against a fake sink.

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "boot/byte_size.hpp"
#include "boot/ota_session.hpp"
#include "boot/ota_sink.hpp"
#include "boot/partition_constants.hpp"

namespace {

using boot::OtaSession;
using boot::OtaSessionError;
using boot::OtaState;
using boot::SinkError;
using Block = std::vector<std::uint8_t>;
using Result = std::expected<void, OtaSessionError>;

/// Index of the slot the image is written to.
constexpr boot::SlotNumber kTargetSlot{0};

/// Size of the first block of the usual transfer.
constexpr std::size_t kFirstBlockBytes = 1;

/// Size of the second block of the usual transfer.
constexpr std::size_t kSecondBlockBytes = 2;

/// Size declared for the usual transfer: both blocks together.
constexpr std::size_t kDeclaredBytes = kFirstBlockBytes + kSecondBlockBytes;

/// Calls that the fake sink records.
enum class SinkCall { Begin, Write, Finish, Abort };

/// One recorded call and the bytes it carried (declared size for begin,
/// block size for write, 0 otherwise).
// uses-cert: stamp GOLD 408D-1CC3-FD6C-6045
struct SinkEvent {
    SinkCall call;
    std::size_t bytes;
    bool operator==(const SinkEvent& other) const = default;
};

/// Sink that records every call and fails the one asked for.
// uses-cert: stamp GOLD 828F-3797-D922-9BCE
class FakeSink final : public boot::IOtaSink {
public:
    /// Records the call; fails it when asked to.
    // uses-cert: stamp GOLD 25D1-420F-7FCC-7E8E
    std::expected<void, SinkError> begin(boot::SlotNumber slot,
                                         core::Size<core::bytes> size) override
    {
        beginSlot_ = slot;
        record(SinkCall::Begin,
               static_cast<std::size_t>(size.value()));
        if (failBegin_) {
            return std::unexpected(SinkError::Rejected);
        }
        return {};
    }

    /// Records the block; fails the write whose ordinal was requested.
    // uses-cert: stamp GOLD 0D72-1D46-821F-8122
    std::expected<void, SinkError> write(
        std::span<const std::uint8_t> block) override
    {
        record(SinkCall::Write, block.size());
        if (writeCount() == failWriteNumber_) {
            return std::unexpected(SinkError::StorageFailed);
        }
        return {};
    }

    /// Records the call; fails it when asked to.
    // uses-cert: stamp GOLD 1EAB-DE44-6565-F0A3
    std::expected<void, SinkError> finish() override
    {
        record(SinkCall::Finish, 0);
        if (failFinish_) {
            return std::unexpected(SinkError::StorageFailed);
        }
        return {};
    }

    /// Records the call.
    // uses-cert: stamp GOLD 5284-D2D0-7D8F-91B4
    void abort() noexcept override
    {
        record(SinkCall::Abort, 0);
    }

    /// Makes the next begin() fail.
    // uses-cert: stamp GOLD 9E86-3485-3893-B0EB
    void failBegin() noexcept
    {
        failBegin_ = true;
    }

    /// Makes the next finish() fail.
    // uses-cert: stamp GOLD E749-20AC-683E-A440
    void failFinish() noexcept
    {
        failFinish_ = true;
    }

    /// Makes the write with this ordinal (1 for the first) fail.
    // uses-cert: stamp GOLD 47D7-8C8D-A800-4FEC
    void failWriteNumber(std::size_t ordinal) noexcept
    {
        failWriteNumber_ = ordinal;
    }

    /// Every call received, in order.
    // uses-cert: stamp GOLD 3806-0EDE-927E-16E8
    [[nodiscard]] const std::vector<SinkEvent>& events() const noexcept
    {
        return events_;
    }

    /// Slot passed to the last begin().
    // uses-cert: stamp GOLD 3F1B-5459-00F0-3172
    [[nodiscard]] boot::SlotNumber beginSlot() const noexcept
    {
        return beginSlot_;
    }

private:
    // uses-cert: stamp GOLD EAD9-2E33-C2EB-F9BC
    void record(SinkCall call, std::size_t bytes)
    {
        events_.push_back({call, bytes});
    }

    // uses-cert: stamp GOLD 01C2-374F-77C2-17F6
    [[nodiscard]] std::size_t writeCount() const noexcept
    {
        std::size_t count = 0;
        for (const SinkEvent& event : events_) {
            if (event.call == SinkCall::Write) {
                ++count;
            }
        }
        return count;
    }

    std::vector<SinkEvent> events_;
    bool failBegin_ = false;
    bool failFinish_ = false;
    std::size_t failWriteNumber_ = 0;
    boot::SlotNumber beginSlot_{0};
};

/// Fixture: a session on a fake sink with a real slot capacity.
// uses-cert: stamp GOLD CEDE-3FD4-9F49-8918
class OtaSessionTest : public ::testing::Test {
protected:
    /// Pushes a block of the given size filled with zeros.
    // uses-cert: stamp GOLD 545D-D786-DC8D-1004
    Result pushBytes(std::size_t size)
    {
        return session.push(Block(size, 0));
    }

    /// Starts the usual transfer into the target slot.
    // uses-cert: stamp GOLD CED9-E6F7-1259-B7AB
    Result startUsualTransfer()
    {
        return session.start(kTargetSlot, boot::byteSize(kDeclaredBytes));
    }

    FakeSink sink;
    OtaSession session{sink, boot::kOtaSlotCapacityBytes};
};

/// Fails the test unless the result was refused with the given reason.
// uses-cert: stamp GOLD 8233-199E-7400-4BFC
void expectRefused(const Result& result, OtaSessionError reason)
{
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), reason);
}

}  // namespace

// uses-cert: stamp GOLD 3486-16B0-30ED-6777
TEST_F(OtaSessionTest, StartPassesSlotAndDeclaredSizeToTheSink)
{
    EXPECT_TRUE(startUsualTransfer().has_value());
    EXPECT_EQ(sink.beginSlot(), kTargetSlot);
    EXPECT_EQ(sink.events(),
              (std::vector<SinkEvent>{{SinkCall::Begin, kDeclaredBytes}}));
    EXPECT_EQ(session.state(), OtaState::Receiving);
}

// uses-cert: stamp GOLD 776A-87FA-7A3A-E16F
TEST_F(OtaSessionTest, PushBeforeStartIsWrongStateAndNeverWrites)
{
    expectRefused(pushBytes(kFirstBlockBytes), OtaSessionError::WrongState);
    EXPECT_TRUE(sink.events().empty());
    EXPECT_EQ(session.state(), OtaState::Idle);
}

// uses-cert: stamp GOLD B432-88B9-C0B0-E493
TEST_F(OtaSessionTest, FinishBeforeStartIsWrongState)
{
    expectRefused(session.finish(), OtaSessionError::WrongState);
    EXPECT_TRUE(sink.events().empty());
}

// uses-cert: stamp GOLD 88BA-B7CE-2F27-E205
TEST_F(OtaSessionTest, SecondStartIsWrongStateAndLeavesTheSinkAlone)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    expectRefused(startUsualTransfer(), OtaSessionError::WrongState);
    EXPECT_EQ(sink.events().size(), 1U);
}

// uses-cert: stamp GOLD 9257-274E-F990-4C4E
TEST_F(OtaSessionTest, ZeroDeclaredSizeIsRefusedWithoutTouchingTheSink)
{
    expectRefused(session.start(kTargetSlot, boot::byteSize(0)),
                  OtaSessionError::SizeZero);
    EXPECT_TRUE(sink.events().empty());
    EXPECT_EQ(session.state(), OtaState::Idle);
}

// uses-cert: stamp GOLD 31A4-DFBB-3CBF-A017
TEST_F(OtaSessionTest, SizeEqualToTheCapacityIsAccepted)
{
    EXPECT_TRUE(
        session.start(kTargetSlot, boot::kOtaSlotCapacityBytes).has_value());
}

// uses-cert: stamp GOLD 0EC8-5A36-A0A3-8DAF
TEST_F(OtaSessionTest, SizeAboveTheCapacityIsRefusedWithoutTouchingTheSink)
{
    expectRefused(
        session.start(kTargetSlot,
                      boot::kOtaSlotCapacityBytes + boot::byteSize(1)),
        OtaSessionError::SizeExceedsSlot);
    EXPECT_TRUE(sink.events().empty());
    EXPECT_EQ(session.state(), OtaState::Idle);
}

// uses-cert: stamp GOLD 8448-0872-E4C4-55F9
TEST_F(OtaSessionTest, FullTransferReachesFinishedInOrder)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    EXPECT_TRUE(pushBytes(kFirstBlockBytes).has_value());
    EXPECT_TRUE(pushBytes(kSecondBlockBytes).has_value());
    EXPECT_TRUE(session.finish().has_value());
    EXPECT_EQ(session.state(), OtaState::Finished);
    EXPECT_EQ(session.received(), boot::byteSize(kDeclaredBytes));
    EXPECT_EQ(sink.events(),
              (std::vector<SinkEvent>{
                  {SinkCall::Begin, kDeclaredBytes},
                  {SinkCall::Write, kFirstBlockBytes},
                  {SinkCall::Write, kSecondBlockBytes},
                  {SinkCall::Finish, 0}}));
}

// uses-cert: stamp GOLD D992-F053-97A7-CB82
TEST_F(OtaSessionTest, SecondFinishIsWrongStateAndDoesNotFinishTwice)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    ASSERT_TRUE(pushBytes(kFirstBlockBytes).has_value());
    ASSERT_TRUE(pushBytes(kSecondBlockBytes).has_value());
    ASSERT_TRUE(session.finish().has_value());
    const std::size_t eventsAtFinish = sink.events().size();
    expectRefused(session.finish(), OtaSessionError::WrongState);
    EXPECT_EQ(sink.events().size(), eventsAtFinish);
    EXPECT_EQ(sink.events().back().call, SinkCall::Finish);
}

// uses-cert: stamp GOLD 7F79-A7D1-F2D5-8E67
TEST_F(OtaSessionTest, BlockBeyondTheDeclaredSizeAbortsWithoutWriting)
{
    ASSERT_TRUE(
        session.start(kTargetSlot, boot::byteSize(kFirstBlockBytes))
            .has_value());
    expectRefused(pushBytes(kSecondBlockBytes),
                  OtaSessionError::OverrunDeclared);
    EXPECT_EQ(sink.events(),
              (std::vector<SinkEvent>{{SinkCall::Begin, kFirstBlockBytes},
                                      {SinkCall::Abort, 0}}));
    EXPECT_EQ(session.state(), OtaState::Aborted);
}

// uses-cert: stamp GOLD 5423-5916-4106-3CFC
TEST_F(OtaSessionTest, FinishWithMissingBytesIsSizeMismatchAndAborts)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    ASSERT_TRUE(pushBytes(kFirstBlockBytes).has_value());
    expectRefused(session.finish(), OtaSessionError::SizeMismatch);
    EXPECT_EQ(sink.events().back().call, SinkCall::Abort);
    EXPECT_EQ(session.state(), OtaState::Aborted);
}

// uses-cert: stamp GOLD 6671-6817-A1F8-D6F9
TEST_F(OtaSessionTest, CancelInTheMiddleAbortsTheSink)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    ASSERT_TRUE(pushBytes(kFirstBlockBytes).has_value());
    session.cancel();
    EXPECT_EQ(sink.events().back().call, SinkCall::Abort);
    EXPECT_EQ(session.state(), OtaState::Aborted);
}

// uses-cert: stamp GOLD 35D6-B45C-1FD3-A162
TEST_F(OtaSessionTest, PushAfterCancelIsWrongStateAndNeverWrites)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    session.cancel();
    const std::size_t eventsAtCancel = sink.events().size();
    expectRefused(pushBytes(kFirstBlockBytes), OtaSessionError::WrongState);
    EXPECT_EQ(sink.events().size(), eventsAtCancel);
}

// uses-cert: stamp GOLD 634E-C62A-065E-06EF
TEST_F(OtaSessionTest, CancelWhenIdleDoesNothing)
{
    session.cancel();
    EXPECT_TRUE(sink.events().empty());
    EXPECT_EQ(session.state(), OtaState::Idle);
}

// uses-cert: stamp GOLD 3BCE-8430-4CED-ACC0
TEST_F(OtaSessionTest, CancelAfterFinishDoesNotAbort)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    ASSERT_TRUE(pushBytes(kFirstBlockBytes).has_value());
    ASSERT_TRUE(pushBytes(kSecondBlockBytes).has_value());
    ASSERT_TRUE(session.finish().has_value());
    session.cancel();
    EXPECT_EQ(session.state(), OtaState::Finished);
    EXPECT_EQ(sink.events().back().call, SinkCall::Finish);
}

// uses-cert: stamp GOLD D147-65BE-A143-364D
TEST_F(OtaSessionTest, SinkWriteFailureMidTransferAbortsAndStopsWriting)
{
    sink.failWriteNumber(2);
    ASSERT_TRUE(startUsualTransfer().has_value());
    ASSERT_TRUE(pushBytes(kFirstBlockBytes).has_value());
    expectRefused(pushBytes(kSecondBlockBytes), OtaSessionError::SinkFailed);
    EXPECT_EQ(session.state(), OtaState::Aborted);
    const std::size_t eventsAtAbort = sink.events().size();
    EXPECT_EQ(sink.events().back().call, SinkCall::Abort);
    expectRefused(pushBytes(kFirstBlockBytes), OtaSessionError::WrongState);
    EXPECT_EQ(sink.events().size(), eventsAtAbort);
}

// uses-cert: stamp GOLD 1022-5B65-5B97-B874
TEST_F(OtaSessionTest, SinkBeginFailureAbortsTheSession)
{
    sink.failBegin();
    expectRefused(startUsualTransfer(), OtaSessionError::SinkFailed);
    EXPECT_EQ(sink.events(),
              (std::vector<SinkEvent>{{SinkCall::Begin, kDeclaredBytes},
                                      {SinkCall::Abort, 0}}));
    EXPECT_EQ(session.state(), OtaState::Aborted);
}

// uses-cert: stamp GOLD 69E7-B02F-3CF9-296A
TEST_F(OtaSessionTest, SinkFinishFailureAbortsTheSession)
{
    sink.failFinish();
    ASSERT_TRUE(startUsualTransfer().has_value());
    ASSERT_TRUE(pushBytes(kFirstBlockBytes).has_value());
    ASSERT_TRUE(pushBytes(kSecondBlockBytes).has_value());
    expectRefused(session.finish(), OtaSessionError::SinkFailed);
    EXPECT_EQ(sink.events().back().call, SinkCall::Abort);
    EXPECT_EQ(session.state(), OtaState::Aborted);
}
