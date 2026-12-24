// uses-cert: stamp-file GOLD 160B-9CCE-D9E4-5538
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
// uses-cert: stamp GOLD F753-ABB7-E4FD-92FD
Octets headerGroup(std::string_view name, std::uint16_t id,
                   const Octets& params = Octets())
{
    return groupOf(
        {.type = kTypeHeader, .id = id},
        headerOf({.body = kPicture}, joined(nameParam(name), params)));
}

/// A body group of the picture cut in kSegment pieces.
// uses-cert: stamp GOLD 9446-334B-154A-C4ED
Octets bodyGroup(std::uint16_t number, std::uint16_t id)
{
    return groupOf({.number = number, .last = number == kLastNumber,
                    .id = id},
                   pieceOf(jpegPicture(), number));
}

/// The whole chain over small slots.
// uses-cert: stamp GOLD FDED-9849-C009-DCCE
struct Rig {
    SmallSlots slots;
    radio::SlideShelf shelf{slots.memory()};
    FakeRadioTime clock;
    FakeDabTime time;
    radio::SlidePresenter presenter{shelf, time, clock};
    radio::SlideCounters counters;
    radio::SlideCollector collector{shelf, presenter, counters};

    // uses-cert: stamp GOLD B1F3-DDE3-8D39-DF9D
    void feed(const Octets& group) { collector.accept(group); }

    // uses-cert: stamp GOLD 9BF2-A3F5-5455-0798
    void body(std::uint16_t id)
    {
        for (const std::uint16_t number :
             {kLastNumber, std::uint16_t{0}, kSecondNumber}) {
            feed(bodyGroup(number, id));
        }
    }

    // uses-cert: stamp GOLD 4363-69D7-0D78-681C
    void picture(std::string_view name, std::uint16_t id)
    {
        feed(headerGroup(name, id));
        body(id);
    }

    // uses-cert: stamp GOLD 053A-626F-EEEE-2C68
    std::uint32_t shownId() const
    {
        const auto now = shelf.current();
        return now ? now->id.value() : 0;
    }
};

// uses-cert: stamp GOLD 8DBE-37A6-66D6-C443
TEST(SlideCollector, PublishesAWholePicture)
{
    Rig rig;
    rig.picture("a", kTransport);
    ASSERT_EQ(rig.shownId(), 1U);
    EXPECT_EQ(rig.shelf.current()->size.value(), kPicture);
    EXPECT_EQ(rig.counters.completed, 1U);
    EXPECT_EQ(rig.counters.discarded, 0U);
}

// uses-cert: stamp GOLD 4D44-0296-1A82-42BB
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

// uses-cert: stamp GOLD A756-BA52-D23E-6881
TEST(SlideCollector, ABodyWithoutHeaderIsNoPicture)
{
    Rig rig;
    rig.body(kTransport);
    EXPECT_EQ(rig.shownId(), 0U);
}

// uses-cert: stamp GOLD 0190-8BF6-38A7-9CBA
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

// uses-cert: stamp GOLD DFF2-4605-2E55-7400
TEST(SlideCollector, CountsWhatItRefuses)
{
    Rig rig;
    rig.feed(Octets());
    rig.feed(groupOf({.type = kTypeHeader, .number = kSecondNumber},
                     Octets(kSegment)));
    rig.feed(groupOf({.type = kTypeHeader}, Octets(kSegment)));
    EXPECT_EQ(rig.counters.discarded, kThirdId);
}

// uses-cert: stamp GOLD C537-47C7-8DBC-DC87
TEST(SlideCollector, CountsASegmentThatDoesNotFit)
{
    Rig rig;
    rig.feed(headerGroup("a", kTransport));
    rig.feed(bodyGroup(0, kTransport));
    rig.feed(groupOf({.number = kSecondNumber, .last = false},
                     Octets(kShortSegment)));
    EXPECT_EQ(rig.counters.discarded, 1U);
}

// uses-cert: stamp GOLD 1939-4F3F-27A3-4F6B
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

// uses-cert: stamp GOLD 9559-E31D-3F8E-F8DC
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

// uses-cert: stamp GOLD F9A3-4CFE-6CFB-B544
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
