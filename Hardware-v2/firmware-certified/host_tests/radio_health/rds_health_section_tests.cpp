// uses-cert: stamp-file GOLD 38AF-0CDE-99C0-DC4B
/// @file
/// Host tests of the "rds" section of the health card.

#include <gtest/gtest.h>

#include <limits>

#include "boot/health_section_constants.hpp"
#include "radio/rds_box.hpp"
#include "radio_health/rds_health_section.hpp"

/// Nothing heard yet.
// uses-cert: stamp GOLD D02D-6EE0-0CEB-31E7
TEST(RdsHealthSection, RendersAnEmptyReception)
{
    const radio::RdsBox box;
    const radio_health::RdsHealthSection section(box);
    EXPECT_EQ(section.name().text(), "rds");
    EXPECT_EQ(section.renderValue()->text(),
              R"({"sync":false,"groups":0,"rejected":0,"lost":0})");
}

/// The published synchronization and counters; the widest still fit.
// uses-cert: stamp GOLD 1810-6973-D258-9A60
TEST(RdsHealthSection, RendersTheCounters)
{
    radio::RdsBox box;
    radio::RdsSnapshot snapshot{};
    snapshot.sync = radio::RdsSync::Locked;
    const std::uint32_t most = std::numeric_limits<std::uint32_t>::max();
    box.publish(snapshot, {most, most, most});
    const auto value = radio_health::RdsHealthSection(box).renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_NE(value->text().find(R"({"sync":true,"groups":)"),
              std::string_view::npos);
    EXPECT_LE(value->text().size(), boot::kMaxHealthSectionBytes);
}
