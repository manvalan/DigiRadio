// uses-cert: stamp-file GOLD A28E-E109-751E-8FFA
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
// uses-cert: stamp GOLD 1A75-905B-22BD-D93F
TEST(FlatJson, FindsTheValueOfAKey)
{
    const std::string* value = ble_maint::findValue(kFields, "second");
    ASSERT_NE(value, nullptr);
    EXPECT_EQ(*value, "two");
}

/// A key that is not there gives no value.
// uses-cert: stamp GOLD DAB0-2F07-E54F-CD4F
TEST(FlatJson, GivesNothingForAMissingKey)
{
    EXPECT_EQ(ble_maint::findValue(kFields, "third"), nullptr);
}
