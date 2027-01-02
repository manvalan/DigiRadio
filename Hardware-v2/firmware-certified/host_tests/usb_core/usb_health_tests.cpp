// uses-cert: stamp-file GOLD DCD2-395F-6E37-D97C
/// @file
/// Host tests of the section "usb" of the health card.

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "boot/health_section_constants.hpp"
#include "usb/usb_constants.hpp"
#include "usb/usb_health.hpp"
#include "usb/usb_words.hpp"
#include "usb_test_constants.hpp"

using usb::CableState;
using usb::DownloadOutcome;
using usb::LinkState;
using usb::UsbHealthView;
using usb::UsbSpeed;

namespace {

/// A radio with the cable in, mounted at full speed, on a chip v0.1.
constexpr UsbHealthView kMounted{CableState::Present, LinkState::Mounted,
                                 UsbSpeed::Full, {0, 1},
                                 DownloadOutcome::None};

/// The place of the longest word of a list.
// uses-cert: stamp GOLD 75AA-4BD3-5679-5E79
std::size_t longestIn(std::span<const std::string_view> words)
{
    std::size_t longest = 0;
    for (std::size_t index = 1; index < words.size(); ++index) {
        if (words[index].size() > words[longest].size()) {
            longest = index;
        }
    }
    return longest;
}

/// The view with every word at its longest and the largest chip numbers.
// uses-cert: stamp GOLD 6920-81B8-2924-A776
UsbHealthView longestView()
{
    constexpr auto most = std::numeric_limits<std::uint8_t>::max();
    return {static_cast<CableState>(longestIn(usb::kCableWords)),
            static_cast<LinkState>(longestIn(usb::kLinkWords)),
            static_cast<UsbSpeed>(longestIn(usb::kSpeedWords)),
            {most, most},
            static_cast<DownloadOutcome>(longestIn(usb::kDownloadWords))};
}

/// The text of the section after one publication.
// uses-cert: stamp GOLD F061-5551-1ADA-3C65
std::string renderedAfter(const UsbHealthView& view)
{
    usb::UsbHealth health;
    health.publish(view);
    const auto value = health.renderValue();
    return value.has_value() ? std::string(value->text()) : std::string{};
}

}  // namespace

/// The member is "usb", null until the USB side publishes.
// uses-cert: stamp GOLD 54B3-5CCC-5021-77C8
TEST(UsbHealth, IsNamedUsbAndSaysNothingBeforeThePublication)
{
    const usb::UsbHealth health;
    EXPECT_EQ(health.name().text(), "usb");
    EXPECT_FALSE(health.renderValue().has_value());
}

/// The five members of the view, in the order of the plan.
// uses-cert: stamp GOLD 8ABC-65EE-8E99-A3A7
TEST(UsbHealth, WritesTheView)
{
    EXPECT_EQ(renderedAfter(kMounted),
              R"({"cable":"present","link":"mounted","speed":"full",)"
              R"("chip":"v0.1","download":"none"})");
}

/// The other words of each member.
// uses-cert: stamp GOLD 956A-23B8-9AD0-FFBC
TEST(UsbHealth, WritesTheOtherWords)
{
    EXPECT_EQ(renderedAfter({CableState::Unknown, LinkState::Off,
                             UsbSpeed::High, {1, 0},
                             DownloadOutcome::Entered}),
              R"({"cable":"unknown","link":"off","speed":"high",)"
              R"("chip":"v1.0","download":"entered"})");
    EXPECT_EQ(renderedAfter({CableState::Absent, LinkState::Installed,
                             UsbSpeed::Full, {0, 0},
                             DownloadOutcome::RefusedBusy}),
              R"({"cable":"absent","link":"installed","speed":"full",)"
              R"("chip":"v0.0","download":"busy"})");
    EXPECT_EQ(usb::wordOf(LinkState::Connected), "connected");
    EXPECT_EQ(usb::wordOf(LinkState::Failed), "failed");
}

/// The speed is negotiated only while mounted: before that it is null.
// uses-cert: stamp GOLD ED28-444F-F45C-05D1
TEST(UsbHealth, SpeedIsNullUntilNegotiated)
{
    EXPECT_EQ(renderedAfter({CableState::Present, LinkState::Connected,
                             std::nullopt, {0, 1}, DownloadOutcome::None}),
              R"({"cable":"present","link":"connected","speed":null,)"
              R"("chip":"v0.1","download":"none"})");
}

/// A later publication replaces the earlier one.
// uses-cert: stamp GOLD C42B-026D-2985-D3AA
TEST(UsbHealth, ShowsTheLastPublication)
{
    usb::UsbHealth health;
    health.publish(kMounted);
    health.publish({CableState::Absent, LinkState::Installed,
                    UsbSpeed::Full, {0, 1}, DownloadOutcome::None});
    ASSERT_TRUE(health.renderValue().has_value());
    EXPECT_TRUE(health.renderValue()->text().starts_with(
        R"({"cable":"absent","link":"installed")"));
}

/// The longest value is the one measured, within the share of the
/// section and so within the limit of every section: it is never written
/// as null.
// uses-cert: stamp GOLD 6732-FCC0-84FD-E69A
TEST(UsbHealth, LongestValueFitsItsShare)
{
    const std::string longest = renderedAfter(longestView());
    EXPECT_EQ(longest.size(), usb_test::kLongestUsbValueBytes) << longest;
    EXPECT_LE(longest.size(), usb::kUsbSectionBytes);
    EXPECT_LE(usb::kUsbSectionBytes, boot::kMaxHealthSectionBytes);
}
