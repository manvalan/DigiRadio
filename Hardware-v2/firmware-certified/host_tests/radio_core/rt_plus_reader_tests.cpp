// uses-cert: stamp-file GOLD 1528-AFC8-96C7-C899
/// @file
/// Host tests of RadioText Plus; vectors of the legacy tests.

#include <gtest/gtest.h>

#include <string>

#include "radio/rt_plus_reader.hpp"
#include "rds_station.hpp"

namespace {

/// The item over the song text.
// uses-cert: stamp GOLD 95EF-53EC-D56E-B5F3
radio::RtPlusItem itemOf(const radio::RtPlusReader& reader)
{
    const std::span<const char> text(radio_test::kSongText);
    return reader.item(std::as_bytes(text).first(
        radio_test::kSongText.find('\r')));
}

/// The text, or "-".
// uses-cert: stamp GOLD 9321-020E-A461-D3B4
std::string shown(const std::optional<radio::RadioText>& text)
{
    return text ? std::string(text->view()) : std::string("-");
}

/// A reader that heard the announcement and then these tags.
// uses-cert: stamp GOLD 9E6B-EBFE-EE2E-9648
radio::RtPlusReader readerWith(const radio_test::RtPlusWords& tags)
{
    radio::RtPlusReader reader;
    reader.apply(radio_test::odaGroup(radio_test::kRtPlusAid));
    reader.apply(radio_test::plusGroup(tags));
    return reader;
}

}  // namespace

/// The tags cut title and artist out of the text.
// uses-cert: stamp GOLD 635F-0184-8564-78D6
TEST(RtPlusReader, SplitsTitleAndArtist)
{
    const auto reader = readerWith(radio_test::kSongTags);
    EXPECT_EQ(shown(itemOf(reader).artist), radio_test::kArtistText);
    EXPECT_EQ(shown(itemOf(reader).title), radio_test::kTitleText);
}

/// Without the 3A announcement of the RT+ id the group means nothing.
// uses-cert: stamp GOLD CD73-2C37-893B-786D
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
// uses-cert: stamp GOLD EA4F-9488-EEBA-B275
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
// uses-cert: stamp GOLD E509-00A6-4ED0-7350
TEST(RtPlusReader, ClipsToTheText)
{
    EXPECT_EQ(shown(itemOf(readerWith(radio_test::kBeyondTags)).title), "-");
    EXPECT_EQ(shown(itemOf(readerWith(radio_test::kLongTitleTags)).title),
              radio_test::kTitleText);
}

/// invalidate() drops the tags and keeps the announcement; reset() both.
// uses-cert: stamp GOLD 03F4-E2A8-704C-2FBF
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
