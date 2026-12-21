// uses-cert: stamp-file GOLD C1A7-1FA9-D2F5-EE6F
/// @file
/// Values used only by the tests of the health sections.
#pragma once

namespace boot_test {

/// Firmware name of the sample build.
constexpr char kSectionsFirmware[] = "digiradio-v2";

/// Name of the first sample section.
constexpr char kFirstSection[] = "radio";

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

}  // namespace boot_test
