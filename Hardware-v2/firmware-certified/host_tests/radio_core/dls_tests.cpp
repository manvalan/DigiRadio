// uses-cert: stamp-file GOLD 7C45-20DC-87A0-54C7
/// @file
/// Host tests of the DLS blocks, of DL Plus and of the label state.

#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "dls_values.hpp"
#include "radio/dynamic_label_state.hpp"

namespace {

using namespace radio_test;

/// Applies a payload that must be well formed.
// uses-cert: stamp GOLD 9AC4-A9E0-DD30-2702
void give(radio::DynamicLabelState& state, const DlsPayload& payload)
{
    const auto block = radio::parseDlsBlock(payload);
    ASSERT_TRUE(block.has_value());
    state.apply(*block);
}

/// A state that shows "Song by Band" with its tags.
// uses-cert: stamp GOLD CC69-DDAB-289E-0632
radio::DynamicLabelState playing()
{
    radio::DynamicLabelState state;
    give(state, messageOf("Song by Band"));
    give(state, songAndBand());
    return state;
}

// uses-cert: stamp GOLD 0F30-C7E2-A9F0-6218
bool isRefused(const DlsPayload& payload)
{
    return !radio::parseDlsBlock(payload).has_value();
}

// uses-cert: stamp GOLD D392-F22E-9FCE-93D6
TEST(Dls, ShowsMessageTitleAndArtist)
{
    const auto view = playing().view();
    EXPECT_EQ(view.text.text(), "Song by Band");
    EXPECT_EQ(view.item.title.text(), "Song");
    EXPECT_EQ(view.item.artist.text(), "Band");
}

// uses-cert: stamp GOLD E373-685A-428F-EB3F
TEST(Dls, PositionsCountCharactersBeforeControlCodes)
{
    DlsPayload message = payloadOf({kPrefixMessage, kSetEbu});
    for (const std::uint8_t each : kAccented) {
        message.push_back(static_cast<std::byte>(each));
    }
    radio::DynamicLabelState state;
    give(state, message);
    give(state, plusOf(kRunningOneTag, kTypeTitle, kAccentStart,
                       kAccentExtra));
    EXPECT_EQ(state.view().text.text(), "a \u00E9b");
    EXPECT_EQ(state.view().item.title.text(), "\u00E9b");
}

// uses-cert: stamp GOLD 6FC9-4F07-CC99-9ED2
TEST(Dls, TakesTheLongestMessageAndRefusesOneMore)
{
    const std::string longest(kLongestMessage, 'a');
    EXPECT_FALSE(isRefused(messageOf(longest)));
    EXPECT_TRUE(isRefused(messageOf(std::string(kTooLongMessage, 'a'))));
}

// uses-cert: stamp GOLD 2C48-5AD5-EA14-E38F
TEST(Dls, RefusesWhatItCannotRead)
{
    EXPECT_TRUE(isRefused(payloadOf({kPrefixMessage})));
    EXPECT_TRUE(isRefused(payloadOf({kPrefixMessage, kSetReserved})));
    EXPECT_TRUE(isRefused(payloadOf({kPrefixUnknown, kLinkZero})));
    EXPECT_TRUE(isRefused(payloadOf({kPrefixPlus, kLinkZero})));
    EXPECT_TRUE(isRefused(
        plusOf(kReservedCid, kTypeTitle, kTitleStart, kTitleExtra)));
    EXPECT_TRUE(isRefused(
        plusOf(kRunningTwoTags, kTypeTitle, kTitleStart, kTitleExtra)));
}

// uses-cert: stamp GOLD EC29-AAC7-2B71-2A07
TEST(Dls, RemovalClearsEverything)
{
    radio::DynamicLabelState state = playing();
    give(state, payloadOf({kPrefixRemove, kLinkZero}));
    EXPECT_EQ(state.view(), radio::DynamicLabelView{});
}

// uses-cert: stamp GOLD 1193-0B84-0E85-A10C
TEST(Dls, ARepeatedMessageKeepsItsTags)
{
    radio::DynamicLabelState state = playing();
    give(state, messageOf("Song by Band"));
    EXPECT_EQ(state.view().item.title.text(), "Song");
}

// uses-cert: stamp GOLD 8ED3-FE4A-F5F2-3EC0
TEST(Dls, AToggledMessageDropsTheTags)
{
    radio::DynamicLabelState state = playing();
    give(state, messageOf("Song by Band", kPrefixMessageToggled));
    EXPECT_TRUE(state.view().item.title.empty());
    give(state, songAndBand());
    EXPECT_TRUE(state.view().item.title.empty());
}

// uses-cert: stamp GOLD 18BD-BCE4-7A4B-C422
TEST(Dls, AStoppedItemShowsNoTitle)
{
    radio::DynamicLabelState state = playing();
    give(state,
         plusOf(kStoppedOneTag, kTypeTitle, kTitleStart, kTitleExtra));
    EXPECT_TRUE(state.view().item.title.empty());
    EXPECT_EQ(state.view().text.text(), "Song by Band");
}

// uses-cert: stamp GOLD DAEF-C422-22DD-4084
TEST(Dls, ANewItemCommandReplacesTheOldOne)
{
    radio::DynamicLabelState state = playing();
    give(state,
         plusOf(kToggledItem, kTypeArtist, kArtistStart, kArtistExtra));
    EXPECT_TRUE(state.view().item.title.empty());
    EXPECT_EQ(state.view().item.artist.text(), "Band");
}

// uses-cert: stamp GOLD 58C2-DEFC-24E2-DD4B
TEST(Dls, DummyDeleteAndFarTagsShowNothing)
{
    radio::DynamicLabelState state = playing();
    give(state, plusOf(kRunningOneTag, kTypeDummy, kTitleStart,
                       kTitleStart));
    EXPECT_EQ(state.view().item, radio::ItemTags{});
    give(state, plusOf(kRunningOneTag, kTypeTitle, kBlankStart,
                       kTitleStart));
    EXPECT_TRUE(state.view().item.title.empty());
    give(state,
         plusOf(kRunningOneTag, kTypeTitle, kFarStart, kTitleExtra));
    EXPECT_TRUE(state.view().item.title.empty());
}

}  // namespace
