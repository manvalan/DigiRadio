// uses-cert: stamp-file GOLD B99C-283A-36CB-DA4A
/// @file
/// Host tests of the sink that tells whether an update is running.

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include <gtest/gtest.h>

#include "boot/ota_activity_sink.hpp"

namespace {

/// What the inner sink was asked.
// uses-cert: stamp GOLD 76CC-AD15-8187-4561
struct InnerLog {
    /// Blocks written.
    int writes{0};
    /// Images finished.
    int finishes{0};
    /// Images given up.
    int aborts{0};
};

/// An inner sink that accepts everything, or refuses begin.
// uses-cert: stamp GOLD B4C4-BA97-92F1-F54E
class InnerSink final : public boot::IOtaSink {
public:
    /// Records the calls in the log, which outlives the sink.
    // uses-cert: stamp GOLD A321-E47B-D0ED-A2B8
    explicit InnerSink(InnerLog& log) noexcept : log_(log) {}

    /// Makes begin fail.
    // uses-cert: stamp GOLD 8202-6A20-1B20-A0D2
    void refuseBegin() noexcept { refuse_ = true; }

    /// Accepts, or refuses when told to.
    // uses-cert: stamp GOLD 8199-67B8-1352-BC4F
    std::expected<void, boot::SinkError> begin(boot::SlotNumber,
                                               core::Size<core::bytes>) override
    {
        if (refuse_) {
            return std::unexpected(boot::SinkError::Rejected);
        }
        return {};
    }

    /// Counts the write.
    // uses-cert: stamp GOLD B733-B864-CA4D-EB7F
    std::expected<void, boot::SinkError> write(
        std::span<const std::uint8_t>) override
    {
        ++log_.writes;
        return {};
    }

    /// Counts the finish.
    // uses-cert: stamp GOLD 8683-59A5-C409-23F6
    std::expected<void, boot::SinkError> finish() override
    {
        ++log_.finishes;
        return {};
    }

    /// Counts the abort.
    // uses-cert: stamp GOLD 64B1-989E-1040-3778
    void abort() noexcept override { ++log_.aborts; }

private:
    InnerLog& log_;
    bool refuse_{false};
};

/// The slot and the size of the images begun here.
constexpr boot::SlotNumber kSlot{0};
constexpr core::Size<core::bytes> kOneByte{1};

}  // namespace

/// Before any image there is no update.
// uses-cert: stamp GOLD 91F5-0B61-D4ED-EE74
TEST(OtaActivitySink, NothingRunsAtFirst)
{
    InnerLog log;
    InnerSink inner(log);
    const boot::OtaActivitySink sink(inner);
    EXPECT_FALSE(sink.inProgress());
}

/// An accepted begin starts the update and a finish ends it.
// uses-cert: stamp GOLD 5BD7-E776-81FF-2CCD
TEST(OtaActivitySink, AcceptedBeginRunsUntilFinish)
{
    InnerLog log;
    InnerSink inner(log);
    boot::OtaActivitySink sink(inner);
    ASSERT_TRUE(sink.begin(kSlot, kOneByte).has_value());
    EXPECT_TRUE(sink.inProgress());
    ASSERT_TRUE(sink.finish().has_value());
    EXPECT_FALSE(sink.inProgress());
    EXPECT_EQ(log.finishes, 1);
}

/// An abort ends the update.
// uses-cert: stamp GOLD C4D4-9B17-A48E-8845
TEST(OtaActivitySink, AbortEndsTheUpdate)
{
    InnerLog log;
    InnerSink inner(log);
    boot::OtaActivitySink sink(inner);
    ASSERT_TRUE(sink.begin(kSlot, kOneByte).has_value());
    sink.abort();
    EXPECT_FALSE(sink.inProgress());
    EXPECT_EQ(log.aborts, 1);
}

/// A refused begin starts nothing and reports the refusal.
// uses-cert: stamp GOLD D1CF-214F-45BF-7B91
TEST(OtaActivitySink, RefusedBeginStartsNothing)
{
    InnerLog log;
    InnerSink inner(log);
    inner.refuseBegin();
    boot::OtaActivitySink sink(inner);
    const auto began = sink.begin(kSlot, kOneByte);
    ASSERT_FALSE(began.has_value());
    EXPECT_EQ(began.error(), boot::SinkError::Rejected);
    EXPECT_FALSE(sink.inProgress());
}

/// A block goes to the inner sink and the update keeps running.
// uses-cert: stamp GOLD 2D39-6867-0433-EACB
TEST(OtaActivitySink, WritesGoToTheInnerSink)
{
    InnerLog log;
    InnerSink inner(log);
    boot::OtaActivitySink sink(inner);
    ASSERT_TRUE(sink.begin(kSlot, kOneByte).has_value());
    const std::array<std::uint8_t, 1> block{};
    ASSERT_TRUE(sink.write(block).has_value());
    EXPECT_EQ(log.writes, 1);
    EXPECT_TRUE(sink.inProgress());
}
