// uses-cert: stamp-file GOLD EED8-873C-117F-E8B6
/// @file
/// Tests of the "xtal" member and of the room it takes in the card.

#include <gtest/gtest.h>

#include "../radio_core/xtal_record_values.hpp"
#include "boot/health_section_constants.hpp"
#include "radio_health/health_member.hpp"
#include "radio_health/xtal_member.hpp"
#include "xtal_member_values.hpp"

namespace {

/// A powered DAB radio with every value at its longest.
// uses-cert: stamp GOLD 9261-854C-DD0F-1353
radio::RadioHealth fullestRadio()
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    health.chip = radio_health_test::kLongestBoot;
    health.dab = radio::DabSignal{};
    health.lastError = radio::RadioError::ImageCorrupt;
    health.images = radio::ImagesReport{radio::SourceChoice::internal(
        radio::FallbackReason::Priority)};
    health.images->store.state = radio::StoreState::CrcBad;
    health.crystal = radio_health_test::kBrokenCrystal;
    return health;
}

}  // namespace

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

// uses-cert: stamp GOLD 95DE-EA41-D8DA-01CB
TEST(XtalMember, KeepsTheWholeRadioObjectWithinTheCard)
{
    const auto member = radio_health::renderRadioMember(fullestRadio());
    EXPECT_LE(member.size(), boot::kMaxHealthSectionBytes);
}
