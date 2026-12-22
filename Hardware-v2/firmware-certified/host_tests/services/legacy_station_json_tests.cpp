// uses-cert: stamp-file GOLD EF30-E51D-4890-25F7
/// @file
/// Tests of the fields of one station object of the legacy firmware.
#include <gtest/gtest.h>

#include "legacy_test_constants.hpp"
#include "svc/legacy_station_constants.hpp"
#include "svc/legacy_station_json.hpp"

namespace {

using namespace legacy_test;
using svc::LegacyStationJson;

}  // namespace

/// Text and number fields are read by name.
// uses-cert: stamp GOLD 3C9C-BAE1-CFE0-C93D
TEST(LegacyStationJsonTest, ReadsTextAndNumberFields)
{
    const LegacyStationJson object(kFields);
    EXPECT_EQ(object.text(svc::kLegacyNameField), "Citt\xC3\xA0");
    EXPECT_EQ(object.number(svc::kLegacyFmKhzField), kFieldKhz);
}

/// A field that is absent or of the other kind reads as nothing.
// uses-cert: stamp GOLD 3009-5577-8544-5C00
TEST(LegacyStationJsonTest, MissingOrWrongKindIsNothing)
{
    const LegacyStationJson object(kWrongFields);
    EXPECT_FALSE(object.text(svc::kLegacyBandField).has_value());
    EXPECT_FALSE(object.text(svc::kLegacyNameField).has_value());
    EXPECT_FALSE(object.number(svc::kLegacyFmKhzField).has_value());
    EXPECT_FALSE(object.number(svc::kLegacySlotField).has_value());
    EXPECT_FALSE(object.number(svc::kLegacyDabIndexField).has_value());
}
