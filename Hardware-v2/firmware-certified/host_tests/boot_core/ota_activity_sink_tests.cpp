// uses-cert: stamp-file GOLD 411B-BC1B-81A8-F989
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
// uses-cert: stamp GOLD 7D2D-68F7-27BB-B2B0
struct InnerLog {
    /// Blocks written.
    int writes{0};
    /// Images finished.
    int finishes{0};
    /// Images given up.
    int aborts{0};
};

/// An inner sink that accepts everything, or refuses begin.
// uses-cert: stamp GOLD AAF8-FAC2-EE13-CBB0
class InnerSink final : public boot::IOtaSink {
public:
    /// Records the calls in the log, which outlives the sink.
    // uses-cert: stamp GOLD E915-D136-D8CD-2C65
    explicit InnerSink(InnerLog& log) noexcept : log_(log) {}

    /// Makes begin fail.
    // uses-cert: stamp GOLD B697-111B-7485-A197
    void refuseBegin() noexcept { refuse_ = true; }

    /// Accepts, or refuses when told to.
    // uses-cert: stamp GOLD 80E3-07CE-0A61-AD08
    std::expected<void, boot::SinkError> begin(boot::SlotNumber,
                                               core::Size<core::bytes>) override
    {
        if (refuse_) {
            return std::unexpected(boot::SinkError::Rejected);
        }
        return {};
    }

    /// Counts the write.
    // uses-cert: stamp GOLD 9925-A422-AA76-17DB
    std::expected<void, boot::SinkError> write(
        std::span<const std::uint8_t>) override
    {
        ++log_.writes;
        return {};
    }

    /// Counts the finish.
    // uses-cert: stamp GOLD B3E4-921E-7B55-75D8
    std::expected<void, boot::SinkError> finish() override
    {
        ++log_.finishes;
        return {};
    }

    /// Counts the abort.
    // uses-cert: stamp GOLD 5B39-433E-C569-83B2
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
// uses-cert: stamp GOLD 3AC6-298B-76E2-985A
TEST(OtaActivitySink, NothingRunsAtFirst)
{
    InnerLog log;
    InnerSink inner(log);
    const boot::OtaActivitySink sink(inner);
    EXPECT_FALSE(sink.inProgress());
}

/// An accepted begin starts the update and a finish ends it.
// uses-cert: stamp GOLD 680C-7D3A-B27F-0B63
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
// uses-cert: stamp GOLD 25C9-3A94-25CE-32C3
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
// uses-cert: stamp GOLD D64B-8E98-7AFB-6B7A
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
// uses-cert: stamp GOLD 0B3C-6FC5-64BC-AE41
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
