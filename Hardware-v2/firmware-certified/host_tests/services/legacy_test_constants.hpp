// uses-cert: stamp-file GOLD BE3F-0405-A465-386E
/// @file
/// Values used by the tests of the legacy station migration.
#pragma once

#include <array>
#include <string_view>

namespace legacy_test {

/// Texts that are well-formed UTF-8 without control characters.
inline constexpr std::array<std::string_view, 5> kPrintableTexts{
    "Rai Radio 3", "Citt\xC3\xA0", "\xE2\x82\xAC", "\xF0\x9F\x8E\xB5",
    "\xED\x9F\xBF"};

/// Texts that are not: stray and missing bytes, an overlong form, a
/// surrogate, a code above U+10FFFF and control characters.
inline constexpr std::array<std::string_view, 10> kUnprintableTexts{
    "\xC3",
    "\x80",
    "\xC0\xAF",
    "\xED\xA0\x80",
    "\xF4\x90\x80\x80",
    "\xE2\x82",
    "A\xC3(",
    std::string_view("A\0B", sizeof("A\0B") - 1),
    "A\nB",
    "A\x7F"};

}  // namespace legacy_test
