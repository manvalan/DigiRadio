// uses-cert: stamp-file GOLD C765-71F3-3324-51C8
/// @file
/// Host tests of the lookup in a flat JSON object.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "ble_maint/flat_json.hpp"

namespace {

/// Two members of an object, with plainly fake values.
const std::vector<ble_maint::JsonField> kFields = {{"first", "one"},
                                                   {"second", "two"}};

}  // namespace

/// The value of a key that is there is found.
// uses-cert: stamp GOLD 0DF0-EB3F-4F79-70DD
TEST(FlatJson, FindsTheValueOfAKey)
{
    const std::string* value = ble_maint::findValue(kFields, "second");
    ASSERT_NE(value, nullptr);
    EXPECT_EQ(*value, "two");
}

/// A key that is not there gives no value.
// uses-cert: stamp GOLD F225-825F-0331-B854
TEST(FlatJson, GivesNothingForAMissingKey)
{
    EXPECT_EQ(ble_maint::findValue(kFields, "third"), nullptr);
}
