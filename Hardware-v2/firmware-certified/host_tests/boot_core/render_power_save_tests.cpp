// uses-cert: stamp-file GOLD 9CA0-0291-3A42-2C08
/// @file
/// Host tests of the sleep of the Wi-Fi station on the health card.

#include <optional>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "boot/health_render.hpp"
#include "boot/health_report.hpp"
#include "boot/json_constants.hpp"
#include "boot/power_save_json_constants.hpp"
#include "boot/power_save_name.hpp"
#include "boot/roam_types.hpp"
#include "roam_test_constants.hpp"

namespace {

/// The member of the sleep with the given JSON value, as the card writes it.
// uses-cert: stamp GOLD 7667-8E39-D9E9-8CC4
std::string powerSaveMember(std::string_view value)
{
    return std::string(boot::kJsonQuote) + boot::kJsonPowerSaveField +
           boot::kJsonQuote + boot::kJsonNameSeparator + std::string(value);
}

/// The member of the sleep with the given name as a JSON string.
// uses-cert: stamp GOLD 4BAC-AA4C-A258-2D08
std::string namedMember(std::string_view name)
{
    return powerSaveMember(boot::kJsonQuote + std::string(name) +
                           boot::kJsonQuote);
}

/// The sample node, with the driver holding the given sleep.
// uses-cert: stamp GOLD DC24-5279-3DBF-F72E
boot::LinkInfo linkHolding(boot::StationPowerSave mode)
{
    return boot::LinkInfo{roam_test::kSampleRssi, roam_test::kSampleBssid,
                          roam_test::kSampleChannel, mode};
}

/// The health card of a board with the given link, or with none.
// uses-cert: stamp GOLD 1A98-7D51-445F-2D00
std::string cardWith(std::optional<boot::LinkInfo> link)
{
    boot::HealthReport report{};
    report.radio.link = link;
    return boot::renderHealth(report, boot::BuildInfo{""});
}

}  // namespace

/// A station the driver keeps awake is reported as "none".
// uses-cert: stamp GOLD AE2D-FF8B-3996-7FB1
TEST(RenderPowerSave, AnAwakeStationIsNone)
{
    const std::string card =
        cardWith(linkHolding(boot::StationPowerSave::None));
    EXPECT_NE(card.find(namedMember(boot::kJsonPowerSaveNone)),
              std::string::npos)
        << card;
}

/// The modem sleep of the driver is reported as "min_modem".
// uses-cert: stamp GOLD 219E-0A6B-C3AE-F925
TEST(RenderPowerSave, TheDefaultModemSleepIsMinModem)
{
    const std::string card =
        cardWith(linkHolding(boot::StationPowerSave::MinModem));
    EXPECT_NE(card.find(namedMember(boot::kJsonPowerSaveMinModem)),
              std::string::npos)
        << card;
}

/// The deepest modem sleep is reported as "max_modem".
// uses-cert: stamp GOLD 4E6B-9526-405F-E673
TEST(RenderPowerSave, TheDeepestModemSleepIsMaxModem)
{
    const std::string card =
        cardWith(linkHolding(boot::StationPowerSave::MaxModem));
    EXPECT_NE(card.find(namedMember(boot::kJsonPowerSaveMaxModem)),
              std::string::npos)
        << card;
}

/// Without a joined node the sleep is null, like the other link members.
// uses-cert: stamp GOLD BAEE-21B2-B6E3-C9FC
TEST(RenderPowerSave, NoLinkIsNull)
{
    const std::string card = cardWith(std::nullopt);
    EXPECT_NE(card.find(powerSaveMember(boot::kJsonNull)), std::string::npos)
        << card;
}

/// Each sleep has its own name: the table follows the order of the enum.
// uses-cert: stamp GOLD 3B1C-B24A-067D-F001
TEST(RenderPowerSave, EachSleepHasItsName)
{
    EXPECT_EQ(boot::powerSaveName(boot::StationPowerSave::None),
              boot::kJsonPowerSaveNone);
    EXPECT_EQ(boot::powerSaveName(boot::StationPowerSave::MinModem),
              boot::kJsonPowerSaveMinModem);
    EXPECT_EQ(boot::powerSaveName(boot::StationPowerSave::MaxModem),
              boot::kJsonPowerSaveMaxModem);
}

/// The names on the card are the ones approved with the plan of R2 and read
/// by the app: written out here, so a renamed constant shows up as a change
/// of the contract.
// uses-cert: stamp GOLD D479-67F2-A11E-EE10
TEST(RenderPowerSave, TheNamesAreTheApprovedOnes)
{
    const std::string awake =
        cardWith(linkHolding(boot::StationPowerSave::None));
    const std::string light =
        cardWith(linkHolding(boot::StationPowerSave::MinModem));
    const std::string deep =
        cardWith(linkHolding(boot::StationPowerSave::MaxModem));
    EXPECT_NE(awake.find(R"("ps":"none")"), std::string::npos) << awake;
    EXPECT_NE(light.find(R"("ps":"min_modem")"), std::string::npos) << light;
    EXPECT_NE(deep.find(R"("ps":"max_modem")"), std::string::npos) << deep;
}
