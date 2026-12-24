// uses-cert: stamp-file GOLD D9A4-CD8E-7AC6-8063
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
// uses-cert: stamp GOLD 2369-9434-D732-505B
struct SinkEvent {
    SinkCall call;
    std::size_t bytes;
    bool operator==(const SinkEvent& other) const = default;
};

/// Sink that records every call and fails the one asked for.
// uses-cert: stamp GOLD 4B41-934A-37FC-6707
class FakeSink final : public boot::IOtaSink {
public:
    /// Records the call; fails it when asked to.
    // uses-cert: stamp GOLD AB6F-178B-70DC-FCAA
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
    // uses-cert: stamp GOLD 438D-8D1F-7069-6781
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
    // uses-cert: stamp GOLD A714-D228-84DF-8858
    std::expected<void, SinkError> finish() override
    {
        record(SinkCall::Finish, 0);
        if (failFinish_) {
            return std::unexpected(SinkError::StorageFailed);
        }
        return {};
    }

    /// Records the call.
    // uses-cert: stamp GOLD 6CDB-AE45-BE52-CDD9
    void abort() noexcept override
    {
        record(SinkCall::Abort, 0);
    }

    /// Makes the next begin() fail.
    // uses-cert: stamp GOLD 79F2-46A7-CD78-5FA7
    void failBegin() noexcept
    {
        failBegin_ = true;
    }

    /// Makes the next finish() fail.
    // uses-cert: stamp GOLD A42D-04B3-516C-43F7
    void failFinish() noexcept
    {
        failFinish_ = true;
    }

    /// Makes the write with this ordinal (1 for the first) fail.
    // uses-cert: stamp GOLD A752-B165-E2DB-E603
    void failWriteNumber(std::size_t ordinal) noexcept
    {
        failWriteNumber_ = ordinal;
    }

    /// Every call received, in order.
    // uses-cert: stamp GOLD 0E4C-AA9D-5A10-5855
    [[nodiscard]] const std::vector<SinkEvent>& events() const noexcept
    {
        return events_;
    }

    /// Slot passed to the last begin().
    // uses-cert: stamp GOLD 9F97-9352-FF21-121F
    [[nodiscard]] boot::SlotNumber beginSlot() const noexcept
    {
        return beginSlot_;
    }

private:
    // uses-cert: stamp GOLD 87CA-B305-2051-9DB6
    void record(SinkCall call, std::size_t bytes)
    {
        events_.push_back({call, bytes});
    }

    // uses-cert: stamp GOLD 589A-CA47-CB83-15D0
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
// uses-cert: stamp GOLD 971C-2FE8-FC54-8F73
class OtaSessionTest : public ::testing::Test {
protected:
    /// Pushes a block of the given size filled with zeros.
    // uses-cert: stamp GOLD 8891-BAB5-40BC-786A
    Result pushBytes(std::size_t size)
    {
        return session.push(Block(size, 0));
    }

    /// Starts the usual transfer into the target slot.
    // uses-cert: stamp GOLD BF78-D651-26F3-1DA2
    Result startUsualTransfer()
    {
        return session.start(kTargetSlot, boot::byteSize(kDeclaredBytes));
    }

    FakeSink sink;
    OtaSession session{sink, boot::kOtaSlotCapacityBytes};
};

/// Fails the test unless the result was refused with the given reason.
// uses-cert: stamp GOLD 4B60-E867-169E-453E
void expectRefused(const Result& result, OtaSessionError reason)
{
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), reason);
}

}  // namespace

// uses-cert: stamp GOLD 7101-9892-5AE8-3640
TEST_F(OtaSessionTest, StartPassesSlotAndDeclaredSizeToTheSink)
{
    EXPECT_TRUE(startUsualTransfer().has_value());
    EXPECT_EQ(sink.beginSlot(), kTargetSlot);
    EXPECT_EQ(sink.events(),
              (std::vector<SinkEvent>{{SinkCall::Begin, kDeclaredBytes}}));
    EXPECT_EQ(session.state(), OtaState::Receiving);
}

// uses-cert: stamp GOLD BCA8-64BF-DB54-C025
TEST_F(OtaSessionTest, PushBeforeStartIsWrongStateAndNeverWrites)
{
    expectRefused(pushBytes(kFirstBlockBytes), OtaSessionError::WrongState);
    EXPECT_TRUE(sink.events().empty());
    EXPECT_EQ(session.state(), OtaState::Idle);
}

// uses-cert: stamp GOLD D4E3-0607-A581-ACF8
TEST_F(OtaSessionTest, FinishBeforeStartIsWrongState)
{
    expectRefused(session.finish(), OtaSessionError::WrongState);
    EXPECT_TRUE(sink.events().empty());
}

// uses-cert: stamp GOLD 7BC0-2B35-52F4-719A
TEST_F(OtaSessionTest, SecondStartIsWrongStateAndLeavesTheSinkAlone)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    expectRefused(startUsualTransfer(), OtaSessionError::WrongState);
    EXPECT_EQ(sink.events().size(), 1U);
}

// uses-cert: stamp GOLD E060-5CC6-E6ED-7A19
TEST_F(OtaSessionTest, ZeroDeclaredSizeIsRefusedWithoutTouchingTheSink)
{
    expectRefused(session.start(kTargetSlot, boot::byteSize(0)),
                  OtaSessionError::SizeZero);
    EXPECT_TRUE(sink.events().empty());
    EXPECT_EQ(session.state(), OtaState::Idle);
}

// uses-cert: stamp GOLD B951-45F4-17F0-1C3D
TEST_F(OtaSessionTest, SizeEqualToTheCapacityIsAccepted)
{
    EXPECT_TRUE(
        session.start(kTargetSlot, boot::kOtaSlotCapacityBytes).has_value());
}

// uses-cert: stamp GOLD 0747-937F-BAA1-F622
TEST_F(OtaSessionTest, SizeAboveTheCapacityIsRefusedWithoutTouchingTheSink)
{
    expectRefused(
        session.start(kTargetSlot,
                      boot::kOtaSlotCapacityBytes + boot::byteSize(1)),
        OtaSessionError::SizeExceedsSlot);
    EXPECT_TRUE(sink.events().empty());
    EXPECT_EQ(session.state(), OtaState::Idle);
}

// uses-cert: stamp GOLD 9F5D-9A58-F54B-E52B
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

// uses-cert: stamp GOLD 3369-664C-BB56-2152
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

// uses-cert: stamp GOLD B97B-E4D9-8245-B721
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

// uses-cert: stamp GOLD 691E-8C82-F4FD-A3DE
TEST_F(OtaSessionTest, FinishWithMissingBytesIsSizeMismatchAndAborts)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    ASSERT_TRUE(pushBytes(kFirstBlockBytes).has_value());
    expectRefused(session.finish(), OtaSessionError::SizeMismatch);
    EXPECT_EQ(sink.events().back().call, SinkCall::Abort);
    EXPECT_EQ(session.state(), OtaState::Aborted);
}

// uses-cert: stamp GOLD 8B43-D219-25B9-74E3
TEST_F(OtaSessionTest, CancelInTheMiddleAbortsTheSink)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    ASSERT_TRUE(pushBytes(kFirstBlockBytes).has_value());
    session.cancel();
    EXPECT_EQ(sink.events().back().call, SinkCall::Abort);
    EXPECT_EQ(session.state(), OtaState::Aborted);
}

// uses-cert: stamp GOLD 382E-6178-256D-39C3
TEST_F(OtaSessionTest, PushAfterCancelIsWrongStateAndNeverWrites)
{
    ASSERT_TRUE(startUsualTransfer().has_value());
    session.cancel();
    const std::size_t eventsAtCancel = sink.events().size();
    expectRefused(pushBytes(kFirstBlockBytes), OtaSessionError::WrongState);
    EXPECT_EQ(sink.events().size(), eventsAtCancel);
}

// uses-cert: stamp GOLD 6E38-5A40-303F-FF30
TEST_F(OtaSessionTest, CancelWhenIdleDoesNothing)
{
    session.cancel();
    EXPECT_TRUE(sink.events().empty());
    EXPECT_EQ(session.state(), OtaState::Idle);
}

// uses-cert: stamp GOLD 3C13-6A72-EC1A-D3A4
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

// uses-cert: stamp GOLD 5E80-4789-358C-D6B7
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

// uses-cert: stamp GOLD 3DA8-A70E-75F5-0107
TEST_F(OtaSessionTest, SinkBeginFailureAbortsTheSession)
{
    sink.failBegin();
    expectRefused(startUsualTransfer(), OtaSessionError::SinkFailed);
    EXPECT_EQ(sink.events(),
              (std::vector<SinkEvent>{{SinkCall::Begin, kDeclaredBytes},
                                      {SinkCall::Abort, 0}}));
    EXPECT_EQ(session.state(), OtaState::Aborted);
}

// uses-cert: stamp GOLD 527A-6812-6173-9AB9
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
