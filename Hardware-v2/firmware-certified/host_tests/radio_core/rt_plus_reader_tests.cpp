// uses-cert: stamp-file GOLD E505-C003-DFF6-8CDC
/// @file
/// Host tests of RadioText Plus; vectors of the legacy tests.

#include <gtest/gtest.h>

#include <string>

#include "radio/rt_plus_reader.hpp"
#include "rds_station.hpp"

namespace {

/// The item over the song text.
// uses-cert: stamp GOLD 8DDC-20E1-DCBB-2A0C
radio::RtPlusItem itemOf(const radio::RtPlusReader& reader)
{
    const std::span<const char> text(radio_test::kSongText);
    return reader.item(std::as_bytes(text).first(
        radio_test::kSongText.find('\r')));
}

/// The text, or "-".
// uses-cert: stamp GOLD 200C-572A-07D1-63CB
std::string shown(const std::optional<radio::RadioText>& text)
{
    return text ? std::string(text->view()) : std::string("-");
}

/// A reader that heard the announcement and then these tags.
// uses-cert: stamp GOLD 1305-6A09-4D37-FE16
radio::RtPlusReader readerWith(const radio_test::RtPlusWords& tags)
{
    radio::RtPlusReader reader;
    reader.apply(radio_test::odaGroup(radio_test::kRtPlusAid));
    reader.apply(radio_test::plusGroup(tags));
    return reader;
}

}  // namespace

/// The tags cut title and artist out of the text.
// uses-cert: stamp GOLD F6D5-3285-5CEC-6733
TEST(RtPlusReader, SplitsTitleAndArtist)
{
    const auto reader = readerWith(radio_test::kSongTags);
    EXPECT_EQ(shown(itemOf(reader).artist), radio_test::kArtistText);
    EXPECT_EQ(shown(itemOf(reader).title), radio_test::kTitleText);
}

/// Without the 3A announcement of the RT+ id the group means nothing.
// uses-cert: stamp GOLD F22D-8319-6481-FAA0
TEST(RtPlusReader, NeedsTheAnnouncement)
{
    radio::RtPlusReader reader;
    reader.apply(radio_test::odaGroup(radio_test::kOtherAid));
    reader.apply(radio_test::odaGroup(radio_test::kRtPlusAid,
                                      radio_test::kBleAllCorrected));
    reader.apply(radio_test::plusGroup(radio_test::kSongTags));
    EXPECT_EQ(shown(itemOf(reader).title), "-");
}

/// Tags count only while the item runs, from clean blocks.
// uses-cert: stamp GOLD E525-A4EF-2D63-B589
TEST(RtPlusReader, NotRunningHidesTheTags)
{
    auto reader = readerWith(radio_test::kSongTags);
    reader.apply(radio_test::plusGroup(radio_test::kStoppedTags,
                                       radio_test::kBleAllCorrected));
    EXPECT_EQ(shown(itemOf(reader).title), radio_test::kTitleText);
    reader.apply(radio_test::plusGroup(radio_test::kStoppedTags));
    EXPECT_EQ(shown(itemOf(reader).title), "-");
    EXPECT_EQ(shown(itemOf(reader).artist), "-");
}

/// A tag past the text is nothing; a long one is cut at the end.
// uses-cert: stamp GOLD 8F64-C040-C1A8-07F7
TEST(RtPlusReader, ClipsToTheText)
{
    EXPECT_EQ(shown(itemOf(readerWith(radio_test::kBeyondTags)).title), "-");
    EXPECT_EQ(shown(itemOf(readerWith(radio_test::kLongTitleTags)).title),
              radio_test::kTitleText);
}

/// invalidate() drops the tags and keeps the announcement; reset() both.
// uses-cert: stamp GOLD FDC8-5A76-D39A-6EC9
TEST(RtPlusReader, InvalidateAndReset)
{
    auto reader = readerWith(radio_test::kSongTags);
    reader.invalidate();
    EXPECT_EQ(shown(itemOf(reader).title), "-");
    reader.apply(radio_test::plusGroup(radio_test::kSongTags));
    EXPECT_EQ(shown(itemOf(reader).title), radio_test::kTitleText);
    reader.reset();
    reader.apply(radio_test::plusGroup(radio_test::kSongTags));
    EXPECT_EQ(shown(itemOf(reader).title), "-");
}
