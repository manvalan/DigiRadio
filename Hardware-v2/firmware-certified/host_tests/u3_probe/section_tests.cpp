// uses-cert: stamp-file GOLD B934-8D5B-CC5A-57D0
/// @file
/// The "u3_probe" member: pending, done and at its longest.

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

#include <gtest/gtest.h>

#include "probe_section.hpp"
#include "section_test_constants.hpp"

namespace {

/// The widest result the registers can give.
// uses-cert: stamp GOLD A78F-8E49-B604-993A
u3probe::ProbeResult widest(std::int32_t error)
{
    constexpr std::uint8_t kAll = std::numeric_limits<std::uint8_t>::max();
    return {'a', error, kAll, {kAll, kAll, kAll},
            {u3probe_test::kWidestFunction, true, true, true, kAll}};
}

/// The text of the member over a record full of this error.
// uses-cert: stamp GOLD 7990-3117-F439-4B94
std::string fullText(std::int32_t error)
{
    u3probe::ProbeRecord record;
    for (std::size_t i = 0; i < u3probe::kProbeCount; ++i) {
        record.keep(i, widest(error));
    }
    record.publish();
    const auto value = u3probe::ProbeSection{record}.renderValue();
    return value ? std::string{value->text()} : std::string{};
}

// uses-cert: stamp GOLD EDB0-9D05-D525-C78A
TEST(U3ProbeSection, IsPendingBeforeTheRecordIsPublished)
{
    const u3probe::ProbeRecord record;
    const auto value = u3probe::ProbeSection{record}.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value->text(), u3probe::kPendingJson);
}

// uses-cert: stamp GOLD 0C94-1ED1-921A-8B90
TEST(U3ProbeSection, FitsOneSectionAtItsLongest)
{
    EXPECT_FALSE(fullText(0).empty());
    EXPECT_FALSE(fullText(std::numeric_limits<std::int32_t>::min()).empty());
}

// uses-cert: stamp GOLD 6473-6D53-EC99-DC3F
TEST(U3ProbeSection, WritesTheAnswerOfAProbe)
{
    u3probe::ProbeRecord record;
    record.keep(0, u3probe_test::kGoodRead);
    record.publish();
    const auto value = u3probe::ProbeSection{record}.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_NE(value->text().find(u3probe_test::kGoodReadJson),
              std::string_view::npos);
}

}  // namespace
