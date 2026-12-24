// uses-cert: stamp-file GOLD 57E1-D63B-8119-E9C5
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
// uses-cert: stamp GOLD 4215-9C81-80D1-384E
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

// uses-cert: stamp GOLD BE11-4B8D-65FD-C091
TEST(XtalMember, TellsTheValuesTheOriginAndTheRecords)
{
    const auto member = radio_health::renderXtalMember(
        radio_health_test::kEepromCrystal);
    EXPECT_EQ(member, radio_health_test::kEepromJson);
}

// uses-cert: stamp GOLD 6DCA-733F-F6B4-9C93
TEST(XtalMember, IsShownWithTheAnalogSideOff)
{
    radio::RadioHealth health{};
    health.crystal = radio_health_test::kEepromCrystal;
    EXPECT_EQ(radio_health::renderRadioMember(health),
              std::string(R"({"analog":false,"xtal":)") +
                  radio_health_test::kEepromJson + "}");
}

// uses-cert: stamp GOLD D9C7-5B87-D0DF-191F
TEST(XtalMember, KeepsTheWholeRadioObjectWithinTheCard)
{
    const auto member = radio_health::renderRadioMember(fullestRadio());
    EXPECT_LE(member.size(), boot::kMaxHealthSectionBytes);
}
