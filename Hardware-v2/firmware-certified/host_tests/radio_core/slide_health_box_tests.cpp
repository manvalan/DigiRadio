// uses-cert: stamp-file GOLD CD98-FF0F-7635-19EC
/// @file
/// Host tests of the published health of the slideshow, also across tasks.

#include <gtest/gtest.h>

#include <thread>

#include "radio/slide_health_box.hpp"
#include "slide_test_constants.hpp"

namespace {

/// A slideshow in the PSRAM that showed and dropped some data.
// uses-cert: stamp GOLD C93B-EAD5-C72C-2108
radio::SlideHealth busySlides()
{
    return radio::SlideHealth{
        radio::SlideMemoryState::Psram,
        radio::SlideCounters{radio_test::kShownSlides,
                             radio_test::kDroppedGroups}};
}

/// Whether the copy is the empty one or the busy one, never a mix.
// uses-cert: stamp GOLD 4D03-A0F3-8CD3-6CBB
bool isWhole(const radio::SlideHealth& read)
{
    const bool busy = read.memory == radio::SlideMemoryState::Psram &&
                      read.counters.completed == radio_test::kShownSlides &&
                      read.counters.discarded == radio_test::kDroppedGroups;
    const bool empty = read.memory == radio::SlideMemoryState::None &&
                       read.counters.completed == 0 &&
                       read.counters.discarded == 0;
    return busy || empty;
}

}  // namespace

/// No memory and no data until the radio task publishes.
// uses-cert: stamp GOLD BE8F-DFF0-518C-C54A
TEST(SlideHealthBox, IsEmptyBeforeThePublish)
{
    const radio::SlideHealthBox box;
    const radio::SlideHealth read = box.slides();
    EXPECT_EQ(read.memory, radio::SlideMemoryState::None);
    EXPECT_EQ(read.counters.completed, 0U);
    EXPECT_EQ(read.counters.discarded, 0U);
}

/// The last publish is what a reader gets.
// uses-cert: stamp GOLD D7D2-A63C-0AF4-8899
TEST(SlideHealthBox, HoldsThePublished)
{
    radio::SlideHealthBox box;
    box.publish(busySlides());
    const radio::SlideHealth read = box.slides();
    EXPECT_EQ(read.memory, radio::SlideMemoryState::Psram);
    EXPECT_EQ(read.counters.completed, radio_test::kShownSlides);
    EXPECT_EQ(read.counters.discarded, radio_test::kDroppedGroups);
}

/// The radio task publishes while another task reads: every read is one
/// whole copy.
// uses-cert: stamp GOLD 3B05-0288-63A8-0CD6
TEST(SlideHealthBox, ReadersSeeWholeCopies)
{
    radio::SlideHealthBox box;
    const radio::SlideHealth busy = busySlides();
    std::thread radioTask([&] {
        for (std::size_t i = 0; i < radio_test::kSlidePublishes; ++i) {
            box.publish(i % 2 == 0 ? busy : radio::SlideHealth{});
        }
    });
    for (std::size_t i = 0; i < radio_test::kSlidePublishes; ++i) {
        EXPECT_TRUE(isWhole(box.slides()));
    }
    radioTask.join();
}
