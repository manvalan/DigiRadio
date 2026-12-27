// uses-cert: stamp-file GOLD AFE5-A864-FFF8-0077
/// @file
/// The health group "services" that main builds is accepted: a refused
/// group would leave the whole member null without a word.

#include <gtest/gtest.h>

#include <algorithm>
#include <span>
#include <string>
#include <string_view>

#include "boot/health_group_constants.hpp"
#include "boot/json_writer.hpp"
#include "dsp_ports/sound_health_constants.hpp"
#include "main_glue/main_glue_rig.hpp"

namespace {

using glue_test::Board;
using glue_test::Radio;

/// The longest of the words.
// uses-cert: stamp GOLD 7928-A35F-968C-E06E
std::string_view longest(std::span<const std::string_view> words)
{
    return *std::ranges::max_element(words, {}, &std::string_view::size);
}

/// The member "sound" with the longest word in each of its fields.
// uses-cert: stamp GOLD 628D-D7F7-5853-2059
std::string longestSoundMember()
{
    using namespace dsp_ports;
    const std::string_view stored = longest(kStoredWords);
    boot::JsonObjectBuilder value;
    value.addText(kSoundLoadField, stored);
    value.addText(kSoundWriteField, longest(kActiveWriteWords));
    value.addText(kSoundRecordsField, stored);
    boot::JsonObjectBuilder member;
    member.addLiteral(kSoundPartName, value.str());
    return member.str();
}

// uses-cert: stamp GOLD 65BB-9A91-EF05-0458
TEST(ServicesHealthGroup, TheGroupOfMainIsAccepted)
{
    Board board;
    const Radio radio{board};

    EXPECT_TRUE(radio.side.sections.group.has_value());
}

}  // namespace

// uses-cert: stamp GOLD A0DA-E4CC-6A71-3527
TEST(ServicesHealthGroup, TheLongestSoundFitsInItsShare)
{
    // The member without the two braces of the object around it.
    const std::size_t bytes = longestSoundMember().size() - 2;

    EXPECT_LE(bytes, boot::kSoundPartBytes);
}
