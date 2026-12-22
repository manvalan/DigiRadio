// uses-cert: stamp-file GOLD 92B7-B4B0-7404-54C0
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
// uses-cert: stamp GOLD 7B5A-150C-D076-E6DD
void give(radio::DynamicLabelState& state, const DlsPayload& payload)
{
    const auto block = radio::parseDlsBlock(payload);
    ASSERT_TRUE(block.has_value());
    state.apply(*block);
}

/// A state that shows "Song by Band" with its tags.
// uses-cert: stamp GOLD 8F22-73C2-B4A0-7E91
radio::DynamicLabelState playing()
{
    radio::DynamicLabelState state;
    give(state, messageOf("Song by Band"));
    give(state, songAndBand());
    return state;
}

// uses-cert: stamp GOLD B28B-0F77-1CBE-8142
bool isRefused(const DlsPayload& payload)
{
    return !radio::parseDlsBlock(payload).has_value();
}

// uses-cert: stamp GOLD 5806-36D5-ED09-7B40
TEST(Dls, ShowsMessageTitleAndArtist)
{
    const auto view = playing().view();
    EXPECT_EQ(view.text.text(), "Song by Band");
    EXPECT_EQ(view.item.title.text(), "Song");
    EXPECT_EQ(view.item.artist.text(), "Band");
}

// uses-cert: stamp GOLD F2F0-563D-1F06-4B71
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

// uses-cert: stamp GOLD 01BA-6EB5-3122-6D12
TEST(Dls, TakesTheLongestMessageAndRefusesOneMore)
{
    const std::string longest(kLongestMessage, 'a');
    EXPECT_FALSE(isRefused(messageOf(longest)));
    EXPECT_TRUE(isRefused(messageOf(std::string(kTooLongMessage, 'a'))));
}

// uses-cert: stamp GOLD 6C08-4D8E-66F0-0F1E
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

// uses-cert: stamp GOLD 0AF4-B53A-1D33-9278
TEST(Dls, RemovalClearsEverything)
{
    radio::DynamicLabelState state = playing();
    give(state, payloadOf({kPrefixRemove, kLinkZero}));
    EXPECT_EQ(state.view(), radio::DynamicLabelView{});
}

// uses-cert: stamp GOLD 8BBE-04E0-08E6-9454
TEST(Dls, ARepeatedMessageKeepsItsTags)
{
    radio::DynamicLabelState state = playing();
    give(state, messageOf("Song by Band"));
    EXPECT_EQ(state.view().item.title.text(), "Song");
}

// uses-cert: stamp GOLD 4508-C969-114E-C7B3
TEST(Dls, AToggledMessageDropsTheTags)
{
    radio::DynamicLabelState state = playing();
    give(state, messageOf("Song by Band", kPrefixMessageToggled));
    EXPECT_TRUE(state.view().item.title.empty());
    give(state, songAndBand());
    EXPECT_TRUE(state.view().item.title.empty());
}

// uses-cert: stamp GOLD A403-4B03-42EE-80E8
TEST(Dls, AStoppedItemShowsNoTitle)
{
    radio::DynamicLabelState state = playing();
    give(state,
         plusOf(kStoppedOneTag, kTypeTitle, kTitleStart, kTitleExtra));
    EXPECT_TRUE(state.view().item.title.empty());
    EXPECT_EQ(state.view().text.text(), "Song by Band");
}

// uses-cert: stamp GOLD F91F-8753-6211-15F6
TEST(Dls, ANewItemCommandReplacesTheOldOne)
{
    radio::DynamicLabelState state = playing();
    give(state,
         plusOf(kToggledItem, kTypeArtist, kArtistStart, kArtistExtra));
    EXPECT_TRUE(state.view().item.title.empty());
    EXPECT_EQ(state.view().item.artist.text(), "Band");
}

// uses-cert: stamp GOLD 268E-BA1C-B0EA-C7DA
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
