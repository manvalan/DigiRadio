// uses-cert: stamp-file GOLD B0C8-FE07-4FE8-3B8E
/// @file
/// Host tests of the ring between the interrupt and the loop, with a writer
/// that stands for the interrupt. The thread test runs under TSan too.

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <span>
#include <thread>

#include "button/edge_ring.hpp"
#include "button/gesture_reader.hpp"
#include "edges.hpp"

using boot::ButtonLevel;
using button::Edge;
using button::EdgeRing;
using button::Overflow;
using namespace button_test;

namespace {

/// The reader's buffer.
using Buffer = std::array<Edge, button::kEdgeSlots>;

/// Pressed for an odd count, released for an even one.
// uses-cert: stamp GOLD 1F19-9950-7918-0BAB
ButtonLevel levelOf(std::size_t at) noexcept
{
    return at % 2 == 0 ? ButtonLevel::Pressed : ButtonLevel::Released;
}

/// Writes that many alternating edges a microsecond apart from that time.
// uses-cert: stamp GOLD 216E-F561-6F78-1F5F
void write(EdgeRing& ring, std::int64_t fromUs, std::size_t count)
{
    for (std::size_t at = 0; at < count; ++at) {
        ring.push(fromUs + static_cast<std::int64_t>(at), levelOf(at));
    }
}

/// The interrupt of the thread test: each edge later than the one before.
// uses-cert: stamp GOLD D287-8FD7-C23A-B1ED
void writeIncreasing(EdgeRing& ring)
{
    for (std::int64_t at = 1; at <= kRaceEdges; ++at) {
        ring.push(at, ButtonLevel::Pressed);
    }
}

/// What the reader of the thread test has seen.
// uses-cert: stamp GOLD 5349-E164-6E68-26AB
struct Read {
    /// Takes what the ring holds and checks the order.
    // uses-cert: stamp GOLD 2075-4EED-4F0B-E098
    void takeFrom(EdgeRing& ring)
    {
        Buffer out{};
        const auto batch = ring.drain(out);
        for (const Edge& edge : std::span{out}.first(batch.count)) {
            ordered = ordered && edge.at.fromOrigin().value() > last;
            last = edge.at.fromOrigin().value();
        }
        taken = batch.count;
    }

    /// Edges of the last read.
    std::size_t taken{0};
    /// Time of the newest edge seen.
    std::int64_t last{0};
    /// Whether every edge was later than the one before.
    bool ordered{true};
};

}  // namespace

// uses-cert: stamp GOLD 1051-F1B7-C0CD-23F4
TEST(EdgeRing, GivesTheEdgesInOrder)
{
    EdgeRing ring;
    Buffer out{};
    write(ring, kUsPerMs, button::kEdgeSlots);

    const auto batch = ring.drain(out);

    ASSERT_EQ(batch.count, button::kEdgeSlots);
    EXPECT_EQ(batch.overflow, Overflow::No);
    EXPECT_EQ(out.front().at.fromOrigin().value(), kUsPerMs);
    EXPECT_EQ(out.front().level, ButtonLevel::Pressed);
    EXPECT_EQ(out.back().level, ButtonLevel::Released);
    EXPECT_EQ(ring.drain(out).count, 0U);
}

// uses-cert: stamp GOLD 18BC-BE05-2664-A329
TEST(EdgeRing, AFullRingDropsAndSaysSoOnce)
{
    EdgeRing ring;
    Buffer out{};
    write(ring, 0, button::kEdgeSlots + 1);

    const auto first = ring.drain(out);
    const auto second = ring.drain(out);

    EXPECT_EQ(first.count, button::kEdgeSlots);
    EXPECT_EQ(first.overflow, Overflow::Yes);
    EXPECT_EQ(second.overflow, Overflow::No);
}

// uses-cert: stamp GOLD A530-3A96-CF8E-8401
TEST(EdgeRing, KeepsTheOrderAcrossTheEndOfTheRing)
{
    EdgeRing ring;
    Buffer out{};
    std::int64_t next = 0;
    for (std::size_t turn = 0; turn < kWrapTurns; ++turn) {
        write(ring, next, kWrapBatch);
        const auto batch = ring.drain(out);
        ASSERT_EQ(batch.count, kWrapBatch);
        EXPECT_EQ(out.front().at.fromOrigin().value(), next);
        next += static_cast<std::int64_t>(kWrapBatch);
    }
}

// uses-cert: stamp GOLD 484E-9EB3-782A-E798
TEST(EdgeRing, ABurstOfBouncesIsNoTouchAndTheNextTouchCounts)
{
    EdgeRing ring;
    button::GestureReader reader;
    Buffer out{};
    for (std::size_t at = 0; at < kBurstEdges; ++at) {
        ring.push(static_cast<std::int64_t>(at) * kBurstStepUs, levelOf(at));
    }
    const auto burst = ring.drain(out);
    ASSERT_EQ(burst.overflow, Overflow::Yes);
    reader.discard();

    ring.push(kSecondPressAtMs * kUsPerMs, ButtonLevel::Pressed);
    ring.push((kSecondPressAtMs + kTapMs) * kUsPerMs, ButtonLevel::Released);
    const auto touch = ring.drain(out);

    EXPECT_EQ(reader.feed({out.data(), touch.count},
                          atMs(kSecondPressAtMs + kTapMs + kSettleMs)),
              button::ButtonGesture::Tap);
}

// uses-cert: stamp GOLD 0480-7190-46D6-7F1C
TEST(EdgeRing, AWriterAndAReaderOnTwoThreads)
{
    EdgeRing ring;
    std::atomic<bool> done{false};
    std::thread interrupt{[&] {
        writeIncreasing(ring);
        done = true;
    }};
    Read read;
    bool last = false;
    while (!last || read.taken > 0) {
        last = done;
        read.takeFrom(ring);
    }
    interrupt.join();

    EXPECT_TRUE(read.ordered);
    EXPECT_GT(read.last, 0);
}
