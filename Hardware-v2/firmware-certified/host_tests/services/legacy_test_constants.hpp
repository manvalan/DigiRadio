// uses-cert: stamp-file GOLD 3237-F668-A5B7-3B1E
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

/// A text as the legacy stored it, and what the legacy showed.
// uses-cert: stamp GOLD 0552-E56D-4092-60A9
struct Unescaped {
    std::string_view stored;
    std::string_view shown;
};

inline constexpr std::array<Unescaped, 9> kUnescapedTexts{{
    {R"(Rai 3)", "Rai 3"},
    {R"(a\\b\/c\"d)", "a\\b/c\"d"},
    {R"(\b\f\n\r\t)", "\b\f\n\r\t"},
    {R"(Citt\u00e0 \u20AC)", "Citt\xC3\xA0 \xE2\x82\xAC"},
    {R"(\ud83c\udfb5)", "\xF0\x9F\x8E\xB5"},
    {R"(\ud83c!)", "\xED\xA0\xBC!"},
    {R"(\x \u12 \u12G4)", R"(\x \u12 \u12G4)"},
    {"a\\", "a\\"},
    {"", ""},
}};

}  // namespace legacy_test
