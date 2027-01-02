// uses-cert: stamp-file GOLD 740B-CD03-BAB2-D4FE
/// @file
/// Values used only by the tests of the health sections.
#pragma once

#include <cstdint>

namespace boot_test {

/// Firmware name of the sample build.
constexpr char kSectionsFirmware[] = "digiradio-v2";

/// Name of the first sample section.
constexpr char kFirstSection[] = "tuner";

/// Name of the second sample section.
constexpr char kSecondSection[] = "dsp";

/// Sample section value: an object.
constexpr char kObjectValue[] = "{\"state\":\"ok\"}";

/// Sample section value: an array.
constexpr char kArrayValue[] = "[1,2]";

/// Sample section value: a string.
constexpr char kStringValue[] = "\"idle\"";

/// Sample section value: a literal.
constexpr char kLiteralValue[] = "true";

/// A card with nested members and a quote inside a text.
constexpr char kNestedCard[] =
    R"({"outer":{"inner":true},"text":"a\":{b"})";

/// Names made only of characters a section name can hold.
constexpr const char *kGoodNames[] = {"dsp", "a_1"};

/// Names holding a byte a section name cannot hold.
constexpr const char *kBadNames[] = {"Dsp", "a-b",  "a b",
                                     "\u00e8", "a\"b", "a\\b"};

/// Texts a section value may be: each is one JSON value.
constexpr const char *kGoodValues[] = {
    "{\"a\":1,\"b\":[true,null]}", "[1,\"x\",{}]",
    "\"q\\\"\\\\\\n\\u0000\"",     "-12.5e+3",
    "true",                        "false",
    "null",                        " \t{\"a\":1}\r\n ",
    "[[[[1]]]]"};

/// Texts that are not one JSON value within the depth of a section.
constexpr const char *kNotJsonValues[] = {
    "{",        "{\"a\":}", "[1,]",     "{\"a\":1,}",
    "1 2",      "{}{}",     "NaN",      "01",
    "1.",       "\"\\x\"",  "\"a\nb\"", "[[[[[1]]]]]",
    "}",        "\"abc",    "tru",      "+1",
    "'a'",      "{a:1}",    "\"\xC3\"", "{\"a\":1,\"a\":2}"};

/// Containers the recogniser of a whole card lets open.
constexpr std::uint8_t kCardDepthLimit = 8;

/// Members the recogniser of a whole card accepts.
constexpr std::uint16_t kCardMemberLimit = 64;


/// Sections the card accepts, and the longest body that allows.
constexpr std::size_t kPinnedHealthSections = 15;
constexpr std::size_t kPinnedHealthBodyBytes = 9660;

}  // namespace boot_test
