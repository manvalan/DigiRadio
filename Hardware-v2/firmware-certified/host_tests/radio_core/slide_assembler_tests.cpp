// uses-cert: stamp-file GOLD 0611-EA06-0239-D7FE
/// @file
/// Host tests of the assembly of a picture.

#include <algorithm>
#include <initializer_list>

#include <gtest/gtest.h>

#include "radio/slide_assembler.hpp"
#include "radio/slide_signature.hpp"
#include "slide_buffers.hpp"
#include "slide_pictures.hpp"

namespace {

using namespace radio_test;

constexpr radio::TransportId kId{kTransport};
constexpr radio::TransportId kNewId{kOtherTransport};

// uses-cert: stamp GOLD D6E3-17BE-62F8-1C8C
radio::MotHeader headerOfSize(std::size_t bytes)
{
    radio::MotHeader header;
    header.body = core::Size<core::bytes>(static_cast<std::int64_t>(bytes));
    header.name = *radio::ContentName::of(octetsOf("a"));
    return header;
}

/// A body segment as parsed.
// uses-cert: stamp GOLD D3D0-B025-D09B-2F89
radio::MscGroup segmentOf(std::uint16_t number, const Octets& bytes,
                          radio::SegmentEnd end = radio::SegmentEnd::More)
{
    radio::MscGroup group;
    group.number = *radio::SegmentNumber::make(number);
    group.end = end;
    group.id = kId;
    group.segment = bytes;
    return group;
}

/// An assembler that has started a picture of kPicture bytes.
// uses-cert: stamp GOLD 92E7-8B8E-7895-D69D
struct Rig {
    SmallSlots slots;
    radio::SlideShelf shelf{slots.memory()};
    radio::SlideAssembler assembler{shelf};
    Octets picture = jpegPicture();
    Octets first = pieceOf(picture, 0);
    Octets second = pieceOf(picture, kSecondNumber);
    Octets tail = pieceOf(picture, kLastNumber);

    // uses-cert: stamp GOLD A673-0FB8-DF7F-2A28
    Rig() { EXPECT_TRUE(assembler.start(kId, headerOfSize(kPicture))); }

    // uses-cert: stamp GOLD 7663-38E3-1D7F-10C6
    bool add(std::uint16_t number)
    {
        const Octets& bytes = number == 0 ? first : second;
        return assembler.add(segmentOf(number, bytes)).has_value();
    }

    // uses-cert: stamp GOLD 8E25-29BA-BC08-D6CD
    bool addTail()
    {
        return assembler
            .add(segmentOf(kLastNumber, tail, radio::SegmentEnd::Last))
            .has_value();
    }

    /// Whether the slot of the finished picture holds its bytes.
    // uses-cert: stamp GOLD A0EE-C8FA-DD99-5FE6
    bool holdsPicture() const
    {
        const auto whole = assembler.finished();
        return whole && std::ranges::equal(
                            std::span(slots.data[whole->slot.value()])
                                .first(kPicture),
                            picture);
    }
};

// uses-cert: stamp GOLD ADFB-4B5A-2388-8A7D
TEST(SlideAssembler, PutsSegmentsOfAnyOrderInPlace)
{
    Rig rig;
    EXPECT_TRUE(rig.addTail());
    EXPECT_TRUE(rig.add(kSecondNumber));
    EXPECT_FALSE(rig.assembler.finished());
    EXPECT_TRUE(rig.add(0));
    EXPECT_TRUE(rig.holdsPicture());
}

// uses-cert: stamp GOLD B51F-381E-35B8-37EC
TEST(SlideAssembler, IgnoresARepeatedSegment)
{
    Rig rig;
    EXPECT_TRUE(rig.add(0));
    EXPECT_TRUE(rig.add(0));
    EXPECT_TRUE(rig.addTail());
    EXPECT_TRUE(rig.addTail());
    EXPECT_FALSE(rig.assembler.finished());
    EXPECT_TRUE(rig.add(kSecondNumber));
    EXPECT_TRUE(rig.holdsPicture());
}

// uses-cert: stamp GOLD 401A-4FA0-355A-43EC
TEST(SlideAssembler, RefusesASegmentThatDoesNotFit)
{
    Rig rig;
    const Octets odd(kShortSegment);
    EXPECT_TRUE(rig.add(0));
    EXPECT_FALSE(rig.assembler.add(segmentOf(kSecondNumber, odd)));
    EXPECT_FALSE(rig.assembler.add(segmentOf(kBeyondNumber, rig.first)));
    EXPECT_FALSE(rig.assembler.add(segmentOf(kSecondNumber, Octets{})));
    EXPECT_FALSE(rig.assembler.add(
        segmentOf(kSecondNumber, rig.tail, radio::SegmentEnd::Last)));
}

// uses-cert: stamp GOLD 0B89-D7A0-15CC-62D7
TEST(SlideAssembler, NothingFollowsTheLast)
{
    Rig rig;
    EXPECT_TRUE(rig.assembler.add(
        segmentOf(kSecondNumber, rig.tail, radio::SegmentEnd::Last)));
    EXPECT_FALSE(rig.assembler.add(segmentOf(kLastNumber, rig.tail)));
    EXPECT_FALSE(rig.addTail());
}

// uses-cert: stamp GOLD 7807-DA47-C8B4-406E
TEST(SlideAssembler, TheLastCannotComeBeforeAnotherOne)
{
    Rig rig;
    EXPECT_TRUE(rig.add(kSecondNumber));
    EXPECT_FALSE(rig.assembler.add(
        segmentOf(0, rig.tail, radio::SegmentEnd::Last)));
}

// uses-cert: stamp GOLD 44E1-F0B5-963E-EC5E
TEST(SlideAssembler, AnotherTransportIdDropsTheObject)
{
    Rig rig;
    EXPECT_TRUE(rig.add(0));
    EXPECT_TRUE(rig.add(kSecondNumber));
    rig.assembler.follow(kNewId);
    EXPECT_TRUE(rig.addTail());
    EXPECT_FALSE(rig.assembler.finished());
}

// uses-cert: stamp GOLD 6BB5-66B1-CC8B-654B
TEST(SlideAssembler, ASegmentOfAnotherObjectDropsTheOldOne)
{
    Rig rig;
    EXPECT_TRUE(rig.add(0));
    radio::MscGroup stray = segmentOf(0, rig.first);
    stray.id = kNewId;
    EXPECT_TRUE(rig.assembler.add(stray));
    EXPECT_TRUE(rig.add(kSecondNumber));
    EXPECT_TRUE(rig.addTail());
    EXPECT_FALSE(rig.assembler.finished());
}

// uses-cert: stamp GOLD C6BE-A113-18B4-EC1A
TEST(SlideAssembler, TheSameHeaderAgainKeepsTheSegments)
{
    Rig rig;
    EXPECT_TRUE(rig.add(0));
    EXPECT_TRUE(rig.add(kSecondNumber));
    EXPECT_TRUE(rig.assembler.start(kId, headerOfSize(kPicture)));
    EXPECT_TRUE(rig.addTail());
    EXPECT_TRUE(rig.holdsPicture());
}

// uses-cert: stamp GOLD 126B-7C65-7E74-2A8B
TEST(SlideAssembler, DropsAPictureOfAnotherFormat)
{
    Rig rig;
    rig.first.front() = std::byte{0};
    EXPECT_TRUE(rig.add(0));
    EXPECT_TRUE(rig.add(kSecondNumber));
    EXPECT_FALSE(rig.addTail());
    EXPECT_FALSE(rig.assembler.finished());
}

// uses-cert: stamp GOLD 67BC-BE84-7EA5-304D
TEST(SlideAssembler, NeedsASlotLargeEnough)
{
    Rig rig;
    rig.assembler.drop();
    EXPECT_FALSE(rig.assembler.start(kId, headerOfSize(kTestSlot + 1)));
    EXPECT_TRUE(rig.assembler.start(kId, headerOfSize(kTestSlot)));
}

// uses-cert: stamp GOLD 43EC-1ACE-7B52-2571
TEST(SlideSignature, KnowsJpegAndPng)
{
    const Octets png(radio::kPngSignature.begin(),
                     radio::kPngSignature.end());
    const Octets jpeg = jpegPicture();
    EXPECT_TRUE(radio::signatureMatches(radio::ImageType::Png, png));
    EXPECT_FALSE(radio::signatureMatches(radio::ImageType::Jpeg, png));
    EXPECT_TRUE(radio::signatureMatches(radio::ImageType::Jpeg, jpeg));
    EXPECT_FALSE(radio::signatureMatches(radio::ImageType::Png, jpeg));
    EXPECT_FALSE(radio::signatureMatches(radio::ImageType::Png, {}));
}

}  // namespace
