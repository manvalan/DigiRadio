// uses-cert: stamp-file GOLD 226C-65AD-226C-5212
/// @file
/// Host tests of the parts "store" and "scan" of the group "radio_extra".

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <utility>

#include "boot/health_group_constants.hpp"
#include "fake_radio_health_source.hpp"
#include "longest_radio_health.hpp"
#include "longest_scan.hpp"
#include "radio_health/radio_extra_parts.hpp"
#include "radio_health/scan_health_section.hpp"
#include "radio_health/store_member.hpp"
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

// uses-cert: stamp GOLD 46F8-4D6C-68E2-843E
TEST(RadioExtraParts, IsTheStore)
{
    const radio_test::FakeRadioHealthSource radio;
    EXPECT_EQ(radio_health::StoreHealthSection(radio).name().text(),
              "store");
}

/// Nothing inspected: no value, which the group writes as null.
// uses-cert: stamp GOLD F27D-A334-1575-40F0
TEST(RadioExtraParts, HasNoValueBeforeTheRadioTellsIt)
{
    const radio_test::FakeRadioHealthSource radio;
    EXPECT_FALSE(
        radio_health::StoreHealthSection(radio).renderValue().has_value());
}

/// The store is in the ESP32 flash: it shows with the analog side off.
// uses-cert: stamp GOLD 7AB7-04AD-3A6B-C4CB
TEST(RadioExtraParts, ShowsTheStoreWithTheAnalogSideOff)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value.images = radio::ImagesReport{radio::SourceChoice::internal(
        radio::FallbackReason::Priority)};
    EXPECT_EQ(
        boot_test::textOf(
            radio_health::StoreHealthSection(radio).renderValue()),
        R"({"state":"absent","source":"internal","reason":"priority"})");
}

/// At its longest (three images with a bad CRC, the internal copy with its
/// longest reason) the store is the member of its renderer and stays
/// within its share of the group.
// uses-cert: stamp GOLD EFC0-1DA0-613C-9059
TEST(RadioExtraParts, TheStoreFitsItsShareAtItsLongest)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = radio_health_test::longestRadio();
    const radio_health::StoreHealthSection store(radio);
    EXPECT_EQ(boot_test::textOf(store.renderValue()),
              radio_health::renderStoreMember(*radio.value.images));
    EXPECT_LE(memberOf(store).size(), boot::kStorePartBytes);
}

/// The scan at its longest, with each error, stays within its share.
// uses-cert: stamp GOLD 7512-C8F9-2362-A061
TEST(RadioExtraParts, TheScanFitsItsShareAtItsLongest)
{
    radio_health_test::FixedScanSource source;
    const radio_health::ScanHealthSection scan{source};
    const auto last = std::to_underlying(radio::kLastRadioError);
    for (std::size_t error = 0; error <= last; ++error) {
        source.value = radio_health_test::longestScan(
            static_cast<radio::RadioError>(error));
        EXPECT_LE(memberOf(scan).size(), boot::kScanPartBytes);
    }
}
