// uses-cert: stamp-file GOLD F411-6CC6-F7C5-3490
/// @file
/// Host tests of the slideshow from the data groups to the shelf.

#include <array>

#include <gtest/gtest.h>

#include "fake_radio_time.hpp"
#include "fake_slide_parts.hpp"
#include "mot_headers.hpp"
#include "radio/slide_collector.hpp"
#include "slide_buffers.hpp"
#include "slide_pictures.hpp"

namespace {

using namespace radio_test;

/// The header group of a picture of kPicture bytes.
// uses-cert: stamp GOLD 9D10-9AAF-5C96-1BDB
Octets headerGroup(std::string_view name, std::uint16_t id,
                   const Octets& params = Octets())
{
    return groupOf(
        {.type = kTypeHeader, .id = id},
        headerOf({.body = kPicture}, joined(nameParam(name), params)));
}

/// A body group of the picture cut in kSegment pieces.
// uses-cert: stamp GOLD AF15-FA57-447D-F5AE
Octets bodyGroup(std::uint16_t number, std::uint16_t id)
{
    return groupOf({.number = number, .last = number == kLastNumber,
                    .id = id},
                   pieceOf(jpegPicture(), number));
}

/// The whole chain over small slots.
// uses-cert: stamp GOLD CC97-E9A9-46EE-3D57
struct Rig {
    SmallSlots slots;
    radio::SlideShelf shelf{slots.memory()};
    FakeRadioTime clock;
    FakeDabTime time;
    radio::SlidePresenter presenter{shelf, time, clock};
    radio::SlideCounters counters;
    radio::SlideCollector collector{shelf, presenter, counters};

    // uses-cert: stamp GOLD 052D-149F-D703-A13C
    void feed(const Octets& group) { collector.accept(group); }

    // uses-cert: stamp GOLD 8A3D-E866-6479-90A8
    void body(std::uint16_t id)
    {
        for (const std::uint16_t number :
             {kLastNumber, std::uint16_t{0}, kSecondNumber}) {
            feed(bodyGroup(number, id));
        }
    }

    // uses-cert: stamp GOLD FCA1-40A0-F08D-727B
    void picture(std::string_view name, std::uint16_t id)
    {
        feed(headerGroup(name, id));
        body(id);
    }

    // uses-cert: stamp GOLD 06E8-8E39-2782-0674
    std::uint32_t shownId() const
    {
        const auto now = shelf.current();
        return now ? now->id.value() : 0;
    }
};

// uses-cert: stamp GOLD 546B-B620-4A5E-7A5C
TEST(SlideCollector, PublishesAWholePicture)
{
    Rig rig;
    rig.picture("a", kTransport);
    ASSERT_EQ(rig.shownId(), 1U);
    EXPECT_EQ(rig.shelf.current()->size.value(), kPicture);
    EXPECT_EQ(rig.counters.completed, 1U);
    EXPECT_EQ(rig.counters.discarded, 0U);
}

// uses-cert: stamp GOLD 9F4E-2E3B-00DA-C76A
TEST(SlideCollector, IgnoresARepetitionOfTheSameName)
{
    Rig rig;
    rig.picture("a", kTransport);
    rig.picture("a", kTransport);
    rig.picture("a", kOtherTransport);
    EXPECT_EQ(rig.shownId(), 1U);
    EXPECT_EQ(rig.counters.completed, 1U);
    rig.picture("b", kTransport);
    EXPECT_EQ(rig.shownId(), 2U);
}

// uses-cert: stamp GOLD 7740-5100-0CF0-A0D1
TEST(SlideCollector, ABodyWithoutHeaderIsNoPicture)
{
    Rig rig;
    rig.body(kTransport);
    EXPECT_EQ(rig.shownId(), 0U);
}

// uses-cert: stamp GOLD 4D9C-B6A4-EFFF-0EF3
TEST(SlideCollector, ANewTransportIdDropsTheUnfinishedObject)
{
    Rig rig;
    rig.feed(headerGroup("a", kTransport));
    rig.feed(bodyGroup(0, kTransport));
    rig.feed(bodyGroup(0, kOtherTransport));
    rig.feed(bodyGroup(kSecondNumber, kTransport));
    rig.feed(bodyGroup(kLastNumber, kTransport));
    EXPECT_EQ(rig.shownId(), 0U);
}

// uses-cert: stamp GOLD 6403-D993-7603-EF03
TEST(SlideCollector, CountsWhatItRefuses)
{
    Rig rig;
    rig.feed(Octets());
    rig.feed(groupOf({.type = kTypeHeader, .number = kSecondNumber},
                     Octets(kSegment)));
    rig.feed(groupOf({.type = kTypeHeader}, Octets(kSegment)));
    EXPECT_EQ(rig.counters.discarded, kThirdId);
}

// uses-cert: stamp GOLD 47BE-7F10-B850-B506
TEST(SlideCollector, CountsASegmentThatDoesNotFit)
{
    Rig rig;
    rig.feed(headerGroup("a", kTransport));
    rig.feed(bodyGroup(0, kTransport));
    rig.feed(groupOf({.number = kSecondNumber, .last = false},
                     Octets(kShortSegment)));
    EXPECT_EQ(rig.counters.discarded, 1U);
}

// uses-cert: stamp GOLD 2F7F-E1D1-AC3C-2C14
TEST(SlideCollector, AHeaderUpdateShowsTheHeldPicture)
{
    Rig rig;
    rig.time.reading = {core::Delay<core::s>(kNowEpoch - 1),
                        rig.clock.now()};
    rig.feed(headerGroup("a", kTransport, timeParam(kValid | kDay | kNoon)));
    rig.body(kTransport);
    EXPECT_EQ(rig.shownId(), 0U);
    const Octets update = headerOf(
        {.body = 0, .type = kTransportType, .subtype = 0},
        joined(nameParam("a"), timeParam(0)));
    rig.feed(groupOf({.type = kTypeHeader, .id = kOtherTransport}, update));
    EXPECT_EQ(rig.shownId(), 1U);
}

// uses-cert: stamp GOLD 6112-6938-0C85-FDAB
TEST(SlideCollector, AnotherPictureTakesThePlaceOfTheHeldOne)
{
    Rig rig;
    rig.time.reading = {core::Delay<core::s>(kNowEpoch - 1),
                        rig.clock.now()};
    rig.feed(headerGroup("a", kTransport, timeParam(kValid | kDay | kNoon)));
    rig.body(kTransport);
    rig.feed(headerGroup("b", kOtherTransport));
    EXPECT_FALSE(rig.presenter.knows(*radio::ContentName::of(
        octetsOf(std::string_view("@a", 2)))));
    rig.body(kOtherTransport);
    EXPECT_EQ(rig.shownId(), 1U);
}

// uses-cert: stamp GOLD AAD3-8BF1-5FF8-68CE
TEST(SlideCollector, ResetWithdrawsAndForgets)
{
    Rig rig;
    rig.picture("a", kTransport);
    rig.feed(headerGroup("b", kOtherTransport));
    rig.collector.reset();
    EXPECT_EQ(rig.shownId(), 0U);
    rig.body(kOtherTransport);
    EXPECT_EQ(rig.shownId(), 0U);
    rig.picture("a", kTransport);
    EXPECT_EQ(rig.shownId(), 2U);
}

}  // namespace
