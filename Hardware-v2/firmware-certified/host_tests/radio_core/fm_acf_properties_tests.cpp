// uses-cert: stamp-file GOLD 53DE-7A5B-E5C0-03BD
/// @file
/// Host tests of the FM soft mute, high cut and blend property list: the
/// factory profile gives exactly the factory codes of AN649.

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <utility>

#include "fm_acf_property_values.hpp"
#include "radio/fm_acf_constants.hpp"
#include "radio/fm_acf_properties.hpp"
#include "radio/radio_constants.hpp"

namespace {

/// The 16-bit code of a property, from its two bytes.
// uses-cert: stamp GOLD 027F-F2E2-0663-EC82
std::uint16_t codeOf(const radio::Property& property)
{
    const auto high = std::to_integer<std::uint16_t>(property.value().high());
    const auto low = std::to_integer<std::uint16_t>(property.value().low());
    return static_cast<std::uint16_t>((high << radio::kBitsPerByte) | low);
}

/// Every property of the profile against the expected rows, in order.
// uses-cert: stamp GOLD 4A53-3470-09B1-2628
void expectRows(const radio::FmAcfProfile& profile,
                const std::array<radio_test::AcfRow,
                                 radio_test::kAcfRows>& rows)
{
    const auto list = radio::FmAcfProperties::of(profile);
    ASSERT_EQ(list.size(), rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        EXPECT_EQ(std::to_underlying(list[i].id()), rows[i].id)
            << "row " << i;
        EXPECT_EQ(codeOf(list[i]), rows[i].code) << "row " << i;
    }
}

}  // namespace

/// Golden test: the types give back the factory codes of AN649.
// uses-cert: stamp GOLD F5FD-0C46-0FD0-6608
TEST(FmAcfProperties, FactoryProfileIsTheChipDefault)
{
    expectRows(radio::kFmAcfFactory, radio_test::kAcfFactoryRows);
}

/// Every value of the profile goes to its own property.
// uses-cert: stamp GOLD 0EA3-A61D-7E7C-20E6
TEST(FmAcfProperties, EachValueGoesToItsProperty)
{
    expectRows(radio_test::kAcfMarked, radio_test::kAcfMarkedRows);
}
