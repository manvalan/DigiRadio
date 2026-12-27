// uses-cert: stamp-file GOLD 8DEE-2B7C-2A40-D539
/// @file
/// Tests of the "xtal" member and of the room it takes in the card.

#include <gtest/gtest.h>

#include <string>

#include "../radio_core/xtal_record_values.hpp"
#include "boot/health_group_constants.hpp"
#include "boot/health_section_constants.hpp"
#include "radio_health/health_member.hpp"
#include "radio_health/xtal_member.hpp"
#include "longest_radio_health.hpp"
#include "xtal_member_values.hpp"

// uses-cert: stamp GOLD 1088-77E1-CE94-D551
TEST(XtalMember, TellsTheValuesTheOriginAndTheRecords)
{
    const auto member = radio_health::renderXtalMember(
        radio_health_test::kEepromCrystal);
    EXPECT_EQ(member, radio_health_test::kEepromJson);
}

/// The whole radio object at its longest stays within a section now that
/// the crystal is not in it, and the crystal at its longest stays within
/// its share of "radio_extra".
// uses-cert: stamp GOLD E496-FA97-7C33-8537
TEST(XtalMember, KeepsTheWholeRadioObjectWithinTheCard)
{
    const auto radio =
        radio_health::renderRadioMember(radio_health_test::longestRadio());
    EXPECT_LE(radio.size(), boot::kMaxHealthSectionBytes);
    const std::string xtal = std::string(R"("xtal":)") +
                             radio_health::renderXtalMember(
                                 radio_health_test::longestCrystal());
    EXPECT_LE(xtal.size(), boot::kXtalPartBytes);
}
