// uses-cert: stamp-file GOLD 94F8-BA2D-23B7-0ECE
/// @file
/// Host tests of the gestures: recorded bounces, the limits of a touch, a
/// press already held when the edges begin and edges between two rounds.

#include <gtest/gtest.h>

#include <array>
#include <vector>

#include "button/gesture_reader.hpp"
#include "edges.hpp"

using button::ButtonGesture;
using button::Edge;
using button::GestureReader;
using namespace button_test;

namespace {

/// Feeds a press of that length and a round after it has settled.
// uses-cert: stamp GOLD BCA6-5909-C81E-E52D
ButtonGesture pressFor(GestureReader& reader, std::int64_t ms)
{
    const auto edges =
        std::to_array<Edge>({down(kPressAtMs), up(kPressAtMs + ms)});
    return reader.feed(edges, atMs(kPressAtMs + ms + kSettleMs));
}

/// The bouncy press and release, as recorded.
// uses-cert: stamp GOLD B5B7-33F3-1138-139F
std::vector<Edge> bouncy()
{
    std::vector<Edge> edges;
    for (const std::int64_t ms : kBouncyPressMs) {
        edges.push_back(edges.size() % 2 == 0 ? down(ms) : up(ms));
    }
    for (std::size_t at = 0; at < kBouncyReleaseMs.size(); ++at) {
        const std::int64_t ms = kBouncyReleaseMs[at];
        edges.push_back(at % 2 == 0 ? up(ms) : down(ms));
    }
    return edges;
}

}  // namespace

// uses-cert: stamp GOLD 786A-1141-194E-0D14
TEST(GestureReader, ATouchIsSaidOnceItsReleaseIsStable)
{
    GestureReader reader;
    const auto edges = std::to_array<Edge>(
        {down(kPressAtMs), up(kPressAtMs + kTapMs)});
    const std::int64_t released = kPressAtMs + kTapMs;

    EXPECT_EQ(reader.feed(edges, atMs(released + kNotYetStableMs)),
              ButtonGesture::None);
    EXPECT_EQ(reader.feed({}, atMs(released + kStableMs)),
              ButtonGesture::Tap);
    EXPECT_EQ(reader.feed({}, atMs(released + kSettleMs)),
              ButtonGesture::None);
}

// uses-cert: stamp GOLD 5F70-66DB-3135-BAF8
TEST(GestureReader, RecordedBouncesAreOneTouch)
{
    GestureReader reader;

    EXPECT_EQ(reader.feed(bouncy(), atMs(kAfterBouncesMs)),
              ButtonGesture::Tap);
    EXPECT_EQ(reader.feed({}, atMs(kSecondPressAtMs)), ButtonGesture::None);
}

// uses-cert: stamp GOLD DFAD-6B0F-C5C5-9078
TEST(GestureReader, ASpikeIsNothing)
{
    GestureReader reader;

    EXPECT_EQ(pressFor(reader, kSpikeMs), ButtonGesture::None);
}

// uses-cert: stamp GOLD 8FDE-CC1B-3AEF-9629
TEST(GestureReader, ShorterThanATouchIsNothing)
{
    GestureReader reader;

    EXPECT_EQ(pressFor(reader, kTooShortMs), ButtonGesture::None);
}

// uses-cert: stamp GOLD D124-C2D7-B1EB-C7F7
TEST(GestureReader, TheLimitsOfATouch)
{
    GestureReader reader;

    EXPECT_EQ(pressFor(reader, kShortestTapMs), ButtonGesture::Tap);
    EXPECT_EQ(pressFor(reader, kLongestTapMs), ButtonGesture::Tap);
    EXPECT_EQ(pressFor(reader, kFirstIgnoredMs), ButtonGesture::Ignored);
    EXPECT_EQ(pressFor(reader, kLastIgnoredMs), ButtonGesture::Ignored);
    EXPECT_EQ(pressFor(reader, kFirstLongMs), ButtonGesture::Long);
}

/// Three seconds is a long press (Architetto, tasto-lungo-sonno.md): just
/// under it the press is ignored, and a longer one is still long.
// uses-cert: stamp GOLD 3A5D-0DDD-AC04-B4E9
TEST(GestureReader, ThreeSecondsIsALongPress)
{
    GestureReader reader;

    EXPECT_EQ(pressFor(reader, kLastIgnoredMs), ButtonGesture::Ignored);
    EXPECT_EQ(pressFor(reader, kFirstLongMs), ButtonGesture::Long);
    EXPECT_EQ(pressFor(reader, kOldLongMs), ButtonGesture::Long);
}

// uses-cert: stamp GOLD 15E1-C4C3-5B2F-19C1
TEST(GestureReader, APressHeldWhenTheEdgesBeginIsNothing)
{
    GestureReader reader;
    const auto release = std::to_array<Edge>({up(kPressAtMs)});

    EXPECT_EQ(reader.feed(release, atMs(kPressAtMs + kSettleMs)),
              ButtonGesture::None);
    const auto touch = std::to_array<Edge>(
        {down(kSecondPressAtMs), up(kSecondPressAtMs + kTapMs)});
    EXPECT_EQ(reader.feed(touch, atMs(kSecondPressAtMs + kTapMs
                                      + kSettleMs)),
              ButtonGesture::Tap);
}

// uses-cert: stamp GOLD C7C5-F7EC-D459-6F15
TEST(GestureReader, AnEdgeBetweenTwoRoundsIsNotLost)
{
    GestureReader reader;
    const auto press = std::to_array<Edge>({down(kPressAtMs)});
    const auto release = std::to_array<Edge>({up(kPressAtMs + kTapMs)});
    const std::int64_t released = kPressAtMs + kTapMs;

    EXPECT_EQ(reader.feed(press, atMs(kPressAtMs + kRoundMs)),
              ButtonGesture::None);
    EXPECT_EQ(reader.feed(release, atMs(released)), ButtonGesture::None);
    EXPECT_EQ(reader.feed({}, atMs(released + kRoundMs)),
              ButtonGesture::Tap);
}

// uses-cert: stamp GOLD 8065-F43A-EE71-DDF1
TEST(GestureReader, DiscardForgetsThePressUnderWay)
{
    GestureReader reader;
    const auto press = std::to_array<Edge>({down(kPressAtMs)});
    EXPECT_EQ(reader.feed(press, atMs(kPressAtMs + kSettleMs)),
              ButtonGesture::None);

    reader.discard();

    const auto release = std::to_array<Edge>({up(kPressAtMs + kTapMs)});
    EXPECT_EQ(reader.feed(release, atMs(kSecondPressAtMs)),
              ButtonGesture::None);
}

/// A long press says when it began; before any press nothing is known.
// uses-cert: stamp GOLD 5D2E-F22A-ACBD-C575
TEST(GestureReader, ALongPressSaysWhenItBegan)
{
    GestureReader reader;
    EXPECT_FALSE(reader.lastPressedAt());

    ASSERT_EQ(pressFor(reader, kFirstLongMs), ButtonGesture::Long);

    EXPECT_EQ(reader.lastPressedAt(), atMs(kPressAtMs));
}
