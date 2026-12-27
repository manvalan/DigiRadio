// uses-cert: stamp-file GOLD 629F-2718-7AE1-3363
/// @file
/// Tests of the "xtal" member and of the room it takes in the card.

#include <gtest/gtest.h>

#include "../radio_core/xtal_record_values.hpp"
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

// uses-cert: stamp GOLD E374-6CCB-7F53-F29F
TEST(XtalMember, IsShownWithTheAnalogSideOff)
{
    radio::RadioHealth health{};
    health.crystal = radio_health_test::kEepromCrystal;
    EXPECT_EQ(radio_health::renderRadioMember(health),
              std::string(R"({"analog":false,"xtal":)") +
                  radio_health_test::kEepromJson + "}");
}

/// The whole radio object at its longest, the crystal and a DAB error
/// included, stays within a section now that the store is not in it.
// uses-cert: stamp GOLD B987-B65A-94EB-7381
TEST(XtalMember, KeepsTheWholeRadioObjectWithinTheCard)
{
    const auto member =
        radio_health::renderRadioMember(radio_health_test::longestRadio());
    EXPECT_LE(member.size(), boot::kMaxHealthSectionBytes);
}
