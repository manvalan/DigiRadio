// uses-cert: stamp-file GOLD B036-0B73-6D12-8BE6
/// @file
/// The same frames come out wherever TCP cuts the flow.

#include <gtest/gtest.h>

#include <algorithm>
#include <span>
#include <vector>

#include "stream/phone_pcm_framer.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::PhoneFrame;
using stream::PhonePcmFramer;
using namespace stream_test;

using Bytes = std::vector<std::uint8_t>;
using Frames = std::vector<PhoneFrame>;

// uses-cert: stamp GOLD 18DF-4682-2E7D-68F6
Bytes wire()
{
    return Bytes(kPhoneBytes.begin(), kPhoneBytes.end());
}

// uses-cert: stamp GOLD 3F90-2296-5426-F98D
Frames expected()
{
    Frames out;
    for (std::size_t i = 0; i < kPhoneFrames; ++i) {
        out.push_back({kPhoneSamples[2 * i], kPhoneSamples[2 * i + 1]});
    }
    return out;
}

/// Feeds one read, with room for so many frames at a time.
// uses-cert: stamp GOLD F2B1-A603-10A2-FF63
void feed(PhonePcmFramer& framer, std::span<const std::uint8_t> in,
          std::size_t room, Frames& out)
{
    Frames block(room);
    std::size_t before = 0;
    do {
        before = in.size();
        std::span<PhoneFrame> left(block);
        framer.frame(in, left);
        out.insert(out.end(), block.begin(),
                   block.begin() + (room - left.size()));
    } while (!in.empty() && in.size() < before);
    EXPECT_TRUE(in.empty());
}

// uses-cert: stamp GOLD D9C0-7CB4-7387-C16D
TEST(PhonePcmFramer, SpellsLittleEndianStereoFrames)
{
    PhonePcmFramer framer;
    Frames out;
    feed(framer, wire(), kPhoneRoom, out);
    EXPECT_EQ(out, expected());
}

/// The frames of the flow read in two pieces, cut at this byte.
// uses-cert: stamp GOLD FF38-1B90-F9AC-6CB8
Frames cutAt(std::size_t cut)
{
    const Bytes all = wire();
    const std::span<const std::uint8_t> flow(all);
    PhonePcmFramer framer;
    Frames out;
    feed(framer, flow.first(cut), kPhoneRoom, out);
    feed(framer, flow.subspan(cut), kPhoneRoom, out);
    return out;
}

// uses-cert: stamp GOLD C9B6-FF43-0F9B-BC28
TEST(PhonePcmFramer, GivesTheSameFramesCutAtAnyPosition)
{
    for (std::size_t cut = 0; cut <= kPhoneBytes.size(); ++cut) {
        EXPECT_EQ(cutAt(cut), expected()) << cut;
    }
}

// uses-cert: stamp GOLD B251-E10B-05BC-1553
TEST(PhonePcmFramer, KeepsTheStrayBytesOneByteAtATime)
{
    const Bytes all = wire();
    const std::span<const std::uint8_t> flow(all);
    PhonePcmFramer framer;
    Frames out;
    for (std::size_t i = 0; i < flow.size(); ++i) {
        feed(framer, flow.subspan(i, 1), kPhoneRoom, out);
    }
    EXPECT_EQ(out, expected());
}

// uses-cert: stamp GOLD 93C2-381F-A395-1E44
TEST(PhonePcmFramer, LeavesInTheInputWhatFindsNoRoom)
{
    PhonePcmFramer framer;
    Frames out;
    feed(framer, wire(), 1, out);
    EXPECT_EQ(out, expected());
}

// uses-cert: stamp GOLD ED8B-F111-28F1-2E86
TEST(PhonePcmFramer, TakesNothingWithoutRoom)
{
    const Bytes all = wire();
    std::span<const std::uint8_t> in(all);
    std::span<PhoneFrame> none;
    PhonePcmFramer framer;
    framer.frame(in, none);
    EXPECT_EQ(in.size(), all.size());
    Frames out;
    feed(framer, in, kPhoneRoom, out);
    EXPECT_EQ(out, expected());
}

}  // namespace
