// uses-cert: stamp-file GOLD 0A70-FB4D-C2D0-693A
/// @file
/// No member of the health card that main composes is null at its
/// declared worst case: each value fits the limit of a section, and each
/// part of a group fits its share. A section over the limit, or a part over
/// its share, is written as null: exactly when a fault should be read.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <string_view>

#include "boot/group_health_section.hpp"
#include "boot/health_group_constants.hpp"
#include "boot/health_section_constants.hpp"
#include "boot/health_sections.hpp"
#include "boot/json_constants.hpp"
#include "worst_cases.hpp"

namespace {

using health_worst::DeclaredSection;
using health_worst::WorstCase;

/// The value the card writes for the worst case: null when it has none or
/// it is over the limit of a section.
// uses-cert: stamp GOLD 40D4-39F2-F2F4-23D1
std::string writtenValue(const WorstCase& worst)
{
    const DeclaredSection section(worst);
    return boot::healthValueOrNull(section, boot::kMaxHealthSectionBytes);
}

/// The share of a part in its group: the planned one.
// uses-cert: stamp GOLD 1C40-9483-9C11-A18A
std::size_t shareOf(std::string_view part)
{
    const auto planned = std::ranges::find(
        boot::kHealthPartQuotas, part, &boot::HealthPartQuota::name);
    return planned == boot::kHealthPartQuotas.end() ? 0 : planned->bytes;
}

/// The member a part takes in its group: quoted name, colon and value.
// uses-cert: stamp GOLD E4FE-8350-35A0-A7DB
std::size_t memberBytes(const WorstCase& part)
{
    const std::string_view separator = boot::kJsonNameSeparator;
    return part.name.size() + 2 + separator.size() +
           part.value.value_or(boot::kJsonNull).size();
}

}  // namespace

// uses-cert: stamp GOLD E715-BD86-534D-C21C
TEST(HealthWorstCases, CoverEverySectionOfMain)
{
    const auto worst = health_worst::worstSectionsOfMain();
    ASSERT_EQ(worst.size(), health_worst::kMainSectionNames.size());
    for (std::size_t at = 0; at < worst.size(); ++at) {
        EXPECT_EQ(worst[at].name, health_worst::kMainSectionNames[at]);
    }
}

// uses-cert: stamp GOLD EE9B-C253-E5C2-3076
TEST(HealthWorstCases, NoSectionOfMainIsNullAtItsLongest)
{
    for (const WorstCase& worst : health_worst::worstSectionsOfMain()) {
        SCOPED_TRACE(std::string(worst.name) + " " +
                     worst.value.value_or("(none)"));
        ASSERT_TRUE(worst.value.has_value());
        EXPECT_LE(worst.value->size(), boot::kMaxHealthSectionBytes);
        EXPECT_NE(writtenValue(worst), boot::kJsonNull);
    }
}

// uses-cert: stamp GOLD 4102-6C49-EC5E-8703
TEST(HealthWorstCases, NoPartOfServicesIsNullAtItsLongest)
{
    for (const WorstCase& part : health_worst::worstServicesParts()) {
        SCOPED_TRACE(std::string(part.name) + " " + *part.value);
        ASSERT_NE(shareOf(part.name), 0U);
        EXPECT_LE(memberBytes(part), shareOf(part.name));
    }
}

/// A part over its share is null in the group: none is, at the longest.
// uses-cert: stamp GOLD AEAC-65E8-B35B-6A0D
TEST(HealthWorstCases, NoGroupOfMainHasANullPart)
{
    for (const WorstCase& group :
         {health_worst::worstServices(), health_worst::worstRadioExtra()}) {
        SCOPED_TRACE(std::string(group.name) + " " +
                     group.value.value_or("(none)"));
        ASSERT_TRUE(group.value.has_value());
        EXPECT_EQ(group.value->find(boot::kJsonNull), std::string::npos);
    }
}
