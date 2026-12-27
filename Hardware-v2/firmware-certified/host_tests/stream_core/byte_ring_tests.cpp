// uses-cert: stamp-file GOLD D427-69E4-9543-CA44
/// @file
/// The ring keeps the order of the bytes and takes its memory once.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <span>
#include <thread>
#include <vector>

#include "stream/byte_ring.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::ByteRing;
using namespace stream_test;

using Bytes = std::vector<std::uint8_t>;

// uses-cert: stamp GOLD 5426-99B5-DEDC-A00F
class FakeRingMemory : public stream::IRingMemory {
public:
    // uses-cert: stamp GOLD E900-5B03-523D-2A50
    void reserve(core::Size<core::bytes> size) override
    {
        ++reserved;
        if (given == Given::Block) {
            storage.assign(static_cast<std::size_t>(size.value()), 0);
        }
    }

    // uses-cert: stamp GOLD 5EB7-9436-A7BB-024C
    std::span<std::uint8_t> block() const override { return storage; }

    // uses-cert: stamp GOLD CC51-FE3B-D10B-E88D
    void release() override { ++released; }

    enum class Given { Block, Nothing };

    Given given = Given::Block;
    int reserved = 0;
    int released = 0;
    mutable Bytes storage;
};

// uses-cert: stamp GOLD 0D5D-4FA4-E754-1EF7
std::uint8_t patternAt(std::size_t index)
{
    return static_cast<std::uint8_t>(index % kPatternPeriod);
}

// uses-cert: stamp GOLD A815-36AA-EBAB-96CF
Bytes pattern(std::size_t first, std::size_t count)
{
    Bytes out;
    for (std::size_t i = first; i < first + count; ++i) {
        out.push_back(patternAt(i));
    }
    return out;
}

/// Writes and returns how many bytes went in.
// uses-cert: stamp GOLD 51DE-A84A-B497-2232
std::size_t written(ByteRing& ring, const Bytes& bytes)
{
    std::span<const std::uint8_t> in(bytes);
    ring.write(in);
    return bytes.size() - in.size();
}

/// Reads at most count bytes.
// uses-cert: stamp GOLD F0C7-FE58-E78D-54B8
Bytes taken(ByteRing& ring, std::size_t count)
{
    Bytes out(count);
    std::span<std::uint8_t> room(out);
    ring.read(room);
    out.resize(count - room.size());
    return out;
}

// uses-cert: stamp GOLD 12D8-0620-2EE7-54FC
std::size_t levelOf(const ByteRing& ring)
{
    return static_cast<std::size_t>(ring.fill().level().value());
}

// uses-cert: stamp GOLD E0C0-4746-3790-CBD3
TEST(ByteRing, ANewRingIsEmptyAndOfTheCapacityAsked)
{
    FakeRingMemory memory;
    const ByteRing ring(memory, kSmallRing);
    EXPECT_EQ(levelOf(ring), 0U);
    EXPECT_EQ(ring.fill().capacity(), kSmallRing);
}

// uses-cert: stamp GOLD F6EC-D869-D0D2-8AD7
TEST(ByteRing, GivesBackTheBytesInOrder)
{
    FakeRingMemory memory;
    ByteRing ring(memory, kSmallRing);
    EXPECT_EQ(written(ring, pattern(0, kPiece)), kPiece);
    EXPECT_EQ(levelOf(ring), kPiece);
    EXPECT_EQ(taken(ring, kPiece), pattern(0, kPiece));
    EXPECT_EQ(levelOf(ring), 0U);
}

// uses-cert: stamp GOLD 4D49-F895-0595-8342
TEST(ByteRing, WritesOnlyWhatFitsWhenFull)
{
    FakeRingMemory memory;
    ByteRing ring(memory, kSmallRing);
    EXPECT_EQ(written(ring, pattern(0, kOverflowPiece)), kSmallRingBytes);
    EXPECT_EQ(levelOf(ring), kSmallRingBytes);
    EXPECT_EQ(written(ring, pattern(0, kPiece)), 0U);
    EXPECT_EQ(taken(ring, kOverflowPiece), pattern(0, kSmallRingBytes));
}

// uses-cert: stamp GOLD EE9B-412A-284A-1178
TEST(ByteRing, ReadsOnlyWhatThereIsWhenShort)
{
    FakeRingMemory memory;
    ByteRing ring(memory, kSmallRing);
    EXPECT_TRUE(taken(ring, kPiece).empty());
    EXPECT_EQ(written(ring, pattern(0, kPiece)), kPiece);
    EXPECT_EQ(taken(ring, kOverflowPiece), pattern(0, kPiece));
}

// uses-cert: stamp GOLD 34E1-B500-C290-8FC1
TEST(ByteRing, KeepsTheOrderAcrossManyTurns)
{
    FakeRingMemory memory;
    ByteRing ring(memory, kSmallRing);
    std::size_t next = 0;
    for (std::size_t turn = 0; turn < kWrapTurns; ++turn) {
        ASSERT_EQ(written(ring, pattern(next, kPiece)), kPiece);
        ASSERT_EQ(taken(ring, kPiece), pattern(next, kPiece));
        next += kPiece;
    }
}

// uses-cert: stamp GOLD 5BAA-FAD6-CECD-2B2E
TEST(ByteRing, TakesItsMemoryOnceAndGivesItBackAtTheEnd)
{
    FakeRingMemory memory;
    {
        ByteRing ring(memory, kSmallRing);
        for (std::size_t turn = 0; turn < kWrapTurns; ++turn) {
            written(ring, pattern(0, kOverflowPiece));
            taken(ring, kOverflowPiece);
        }
        EXPECT_EQ(memory.reserved, 1);
        EXPECT_EQ(memory.released, 0);
    }
    EXPECT_EQ(memory.reserved, 1);
    EXPECT_EQ(memory.released, 1);
}

// uses-cert: stamp GOLD C4A1-5DEA-3B72-48FE
TEST(ByteRing, WithoutMemoryItTakesNothing)
{
    FakeRingMemory memory;
    memory.given = FakeRingMemory::Given::Nothing;
    {
        ByteRing ring(memory, kSmallRing);
        EXPECT_EQ(ring.fill().capacity().value(), 0);
        EXPECT_EQ(written(ring, pattern(0, kPiece)), 0U);
        EXPECT_TRUE(taken(ring, kPiece).empty());
    }
    EXPECT_EQ(memory.reserved, 1);
    EXPECT_EQ(memory.released, 0);
}

// uses-cert: stamp GOLD 8EFE-CF75-AA72-1103
TEST(ByteRing, NeverAsksForMoreThanTheLargestRing)
{
    FakeRingMemory memory;
    const ByteRing ring(memory, kOversizeRing);
    EXPECT_EQ(ring.fill().capacity(), kFullRing);
}

using Deadline = std::chrono::steady_clock::time_point;

/// A broken ring would stall the two threads for ever.
// uses-cert: stamp GOLD 14D4-6AF9-C733-C22B
bool expired(Deadline deadline)
{
    return std::chrono::steady_clock::now() > deadline;
}

// uses-cert: stamp GOLD 83CA-8E1F-17F2-82F8
void produce(ByteRing& ring, std::size_t total, Deadline deadline)
{
    std::size_t sent = 0;
    while (sent < total && !expired(deadline)) {
        const std::size_t count = std::min(kProducerPiece, total - sent);
        const std::size_t went = written(ring, pattern(sent, count));
        sent += went;
        if (went == 0) {
            std::this_thread::yield();
        }
    }
}

/// The position of the first byte out of order; total when none is.
// uses-cert: stamp GOLD 0326-F6CA-4070-65A0
std::size_t firstWrongByte(ByteRing& ring, std::size_t total,
                           Deadline deadline)
{
    std::size_t received = 0;
    while (received < total && !expired(deadline)) {
        const Bytes got = taken(ring, kConsumerPiece);
        for (const std::uint8_t byte : got) {
            if (byte != patternAt(received)) {
                return received;
            }
            ++received;
        }
        if (got.empty()) {
            std::this_thread::yield();
        }
    }
    return received;
}

// uses-cert: stamp GOLD 6BC6-5D74-0610-7828
TEST(ByteRing, KeepsTheOrderBetweenTwoThreads)
{
    FakeRingMemory memory;
    ByteRing ring(memory, kThreadRing);
    const Deadline deadline =
        std::chrono::steady_clock::now() + kFlowTimeLimit;
    std::thread producer(
        [&ring, deadline] { produce(ring, kFlowBytes, deadline); });
    const std::size_t good = firstWrongByte(ring, kFlowBytes, deadline);
    producer.join();
    EXPECT_EQ(good, kFlowBytes);
    EXPECT_EQ(levelOf(ring), 0U);
}

}  // namespace
