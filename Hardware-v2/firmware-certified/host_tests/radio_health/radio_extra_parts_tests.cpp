// uses-cert: stamp-file GOLD 6371-7203-B61C-82B6
/// @file
/// Host tests of the parts "store" and "xtal" of the group "radio_extra".

#include <gtest/gtest.h>

#include <string>

#include "boot/health_group_constants.hpp"
#include "fake_radio_health_source.hpp"
#include "longest_radio_health.hpp"
#include "radio_health/radio_extra_parts.hpp"
#include "radio_health/store_member.hpp"
#include "radio_health/xtal_member.hpp"
#include "xtal_member_values.hpp"
#include "../section_text.hpp"

namespace {

/// The member a part takes in its group: quoted name, colon and value.
// uses-cert: stamp GOLD AAC3-2936-1617-669A
std::string memberOf(const boot::IHealthSection& part)
{
    const auto value = part.renderValue();
    return '"' + std::string(part.name().text()) + "\":" +
           std::string(value.has_value() ? value->text() : "");
}

}  // namespace

// uses-cert: stamp GOLD 3236-61C9-9F72-2380
TEST(RadioExtraParts, AreTheStoreAndTheCrystal)
{
    const radio_test::FakeRadioHealthSource radio;
    EXPECT_EQ(radio_health::StoreHealthSection(radio).name().text(),
              "store");
    EXPECT_EQ(radio_health::XtalHealthSection(radio).name().text(), "xtal");
}

/// Nothing inspected, nothing resolved: no value, which the group writes as
/// null.
// uses-cert: stamp GOLD CDBF-2EAD-BFBB-6E2F
TEST(RadioExtraParts, HaveNoValueBeforeTheRadioTellsThem)
{
    const radio_test::FakeRadioHealthSource radio;
    EXPECT_FALSE(
        radio_health::StoreHealthSection(radio).renderValue().has_value());
    EXPECT_FALSE(
        radio_health::XtalHealthSection(radio).renderValue().has_value());
}

/// The store is in the ESP32 flash and the crystal is read at the start:
/// both show with the analog side off.
// uses-cert: stamp GOLD 8159-023D-7D86-5DF9
TEST(RadioExtraParts, ShowWithTheAnalogSideOff)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value.images = radio::ImagesReport{radio::SourceChoice::internal(
        radio::FallbackReason::Priority)};
    radio.value.crystal = radio_health_test::kEepromCrystal;
    EXPECT_EQ(
        boot_test::textOf(
            radio_health::StoreHealthSection(radio).renderValue()),
        R"({"state":"absent","source":"internal","reason":"priority"})");
    EXPECT_EQ(boot_test::textOf(
                  radio_health::XtalHealthSection(radio).renderValue()),
              radio_health_test::kEepromJson);
}

/// At their longest each part is the member of its renderer and stays
/// within its share of the group.
// uses-cert: stamp GOLD 27E6-EB1B-6878-EE6C
TEST(RadioExtraParts, FitTheirSharesAtTheirLongest)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = radio_health_test::longestRadio();
    const radio_health::StoreHealthSection store(radio);
    const radio_health::XtalHealthSection xtal(radio);
    EXPECT_EQ(boot_test::textOf(store.renderValue()),
              radio_health::renderStoreMember(*radio.value.images));
    EXPECT_EQ(boot_test::textOf(xtal.renderValue()),
              radio_health::renderXtalMember(*radio.value.crystal));
    EXPECT_LE(memberOf(store).size(), boot::kStorePartBytes);
    EXPECT_LE(memberOf(xtal).size(), boot::kXtalPartBytes);
}
