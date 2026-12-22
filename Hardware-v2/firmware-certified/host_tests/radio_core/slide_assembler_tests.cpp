// uses-cert: stamp-file GOLD 6C00-3F20-AEA4-4C94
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

// uses-cert: stamp GOLD 02DC-EE7A-0447-DD9E
radio::MotHeader headerOfSize(std::size_t bytes)
{
    radio::MotHeader header;
    header.body = core::Size<core::bytes>(static_cast<std::int64_t>(bytes));
    header.name = *radio::ContentName::of(octetsOf("a"));
    return header;
}

/// A body segment as parsed.
// uses-cert: stamp GOLD 5E37-4F03-F242-D2E3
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
// uses-cert: stamp GOLD DBE8-4CE8-8AD4-DF3D
struct Rig {
    SmallSlots slots;
    radio::SlideShelf shelf{slots.memory()};
    radio::SlideAssembler assembler{shelf};
    Octets picture = jpegPicture();
    Octets first = pieceOf(picture, 0);
    Octets second = pieceOf(picture, kSecondNumber);
    Octets tail = pieceOf(picture, kLastNumber);

    // uses-cert: stamp GOLD EE12-C4F7-0A60-4A76
    Rig() { EXPECT_TRUE(assembler.start(kId, headerOfSize(kPicture))); }

    // uses-cert: stamp GOLD 9A95-704C-FE82-5B08
    bool add(std::uint16_t number)
    {
        const Octets& bytes = number == 0 ? first : second;
        return assembler.add(segmentOf(number, bytes)).has_value();
    }

    // uses-cert: stamp GOLD 09A8-2B59-2DB9-46DB
    bool addTail()
    {
        return assembler
            .add(segmentOf(kLastNumber, tail, radio::SegmentEnd::Last))
            .has_value();
    }

    /// Whether the slot of the finished picture holds its bytes.
    // uses-cert: stamp GOLD 6F22-6241-7E03-A404
    bool holdsPicture() const
    {
        const auto whole = assembler.finished();
        return whole && std::ranges::equal(
                            std::span(slots.data[whole->slot.value()])
                                .first(kPicture),
                            picture);
    }
};

// uses-cert: stamp GOLD 1C65-31DC-FF5E-5F56
TEST(SlideAssembler, PutsSegmentsOfAnyOrderInPlace)
{
    Rig rig;
    EXPECT_TRUE(rig.addTail());
    EXPECT_TRUE(rig.add(kSecondNumber));
    EXPECT_FALSE(rig.assembler.finished());
    EXPECT_TRUE(rig.add(0));
    EXPECT_TRUE(rig.holdsPicture());
}

// uses-cert: stamp GOLD 9DA6-1583-A5D9-1C9B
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

// uses-cert: stamp GOLD 7563-9CAC-AF54-E1F5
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

// uses-cert: stamp GOLD C836-4AAF-6CEF-F215
TEST(SlideAssembler, NothingFollowsTheLast)
{
    Rig rig;
    EXPECT_TRUE(rig.assembler.add(
        segmentOf(kSecondNumber, rig.tail, radio::SegmentEnd::Last)));
    EXPECT_FALSE(rig.assembler.add(segmentOf(kLastNumber, rig.tail)));
    EXPECT_FALSE(rig.addTail());
}

// uses-cert: stamp GOLD 982D-FF67-3D95-E04C
TEST(SlideAssembler, TheLastCannotComeBeforeAnotherOne)
{
    Rig rig;
    EXPECT_TRUE(rig.add(kSecondNumber));
    EXPECT_FALSE(rig.assembler.add(
        segmentOf(0, rig.tail, radio::SegmentEnd::Last)));
}

// uses-cert: stamp GOLD 745B-B6FB-73EA-965E
TEST(SlideAssembler, AnotherTransportIdDropsTheObject)
{
    Rig rig;
    EXPECT_TRUE(rig.add(0));
    EXPECT_TRUE(rig.add(kSecondNumber));
    rig.assembler.follow(kNewId);
    EXPECT_TRUE(rig.addTail());
    EXPECT_FALSE(rig.assembler.finished());
}

// uses-cert: stamp GOLD 90EA-645E-0C49-849E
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

// uses-cert: stamp GOLD 05A4-DD18-4983-A971
TEST(SlideAssembler, TheSameHeaderAgainKeepsTheSegments)
{
    Rig rig;
    EXPECT_TRUE(rig.add(0));
    EXPECT_TRUE(rig.add(kSecondNumber));
    EXPECT_TRUE(rig.assembler.start(kId, headerOfSize(kPicture)));
    EXPECT_TRUE(rig.addTail());
    EXPECT_TRUE(rig.holdsPicture());
}

// uses-cert: stamp GOLD 227F-8849-0222-4526
TEST(SlideAssembler, DropsAPictureOfAnotherFormat)
{
    Rig rig;
    rig.first.front() = std::byte{0};
    EXPECT_TRUE(rig.add(0));
    EXPECT_TRUE(rig.add(kSecondNumber));
    EXPECT_FALSE(rig.addTail());
    EXPECT_FALSE(rig.assembler.finished());
}

// uses-cert: stamp GOLD 7323-D5EC-361E-86B3
TEST(SlideAssembler, NeedsASlotLargeEnough)
{
    Rig rig;
    rig.assembler.drop();
    EXPECT_FALSE(rig.assembler.start(kId, headerOfSize(kTestSlot + 1)));
    EXPECT_TRUE(rig.assembler.start(kId, headerOfSize(kTestSlot)));
}

// uses-cert: stamp GOLD 1C10-D2DB-038A-5F3E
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
