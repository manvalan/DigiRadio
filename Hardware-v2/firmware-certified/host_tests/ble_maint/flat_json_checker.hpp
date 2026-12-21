// uses-cert: stamp-file GOLD 3AD8-D90A-6191-FCD3
/// @file
/// A small strict reader of one flat JSON object, to prove that the status is
/// whole: strings closed and without escapes, plain numbers and literals.
#pragma once

#include <algorithm>
#include <cctype>
#include <string_view>

namespace ble_maint_test {

/// Drops the token from the start of the text; false when it is not there.
// uses-cert: stamp GOLD 8FB9-46A8-180F-DED3
inline bool eat(std::string_view& rest, std::string_view token)
{
    if (!rest.starts_with(token)) {
        return false;
    }
    rest.remove_prefix(token.size());
    return true;
}

/// Drops one quoted string of printable characters.
// uses-cert: stamp GOLD DBCB-BDFA-7AF2-98CA
inline bool eatString(std::string_view& rest)
{
    if (!eat(rest, "\"")) {
        return false;
    }
    const auto end = rest.find('"');
    if (end == std::string_view::npos) {
        return false;
    }
    const bool plain = std::ranges::all_of(
        rest.substr(0, end),
        [](unsigned char c) { return std::isprint(c) != 0 && c != '\\'; });
    rest.remove_prefix(end + 1);
    return plain;
}

/// Drops one number, with an optional minus sign.
// uses-cert: stamp GOLD D5DF-4600-8F7E-71A9
inline bool eatNumber(std::string_view& rest)
{
    eat(rest, "-");
    const auto end = rest.find_first_not_of("0123456789");
    if (end == 0 || end == std::string_view::npos) {
        return false;
    }
    rest.remove_prefix(end);
    return true;
}

/// Drops one value: a string, a literal or a number.
// uses-cert: stamp GOLD ADDE-758D-D033-A927
inline bool eatValue(std::string_view& rest)
{
    if (rest.starts_with('"')) {
        return eatString(rest);
    }
    return eat(rest, "true") || eat(rest, "false") || eat(rest, "null") ||
           eatNumber(rest);
}

/// Drops one member: name, colon and value.
// uses-cert: stamp GOLD F234-5C69-22BC-B8D4
inline bool eatMember(std::string_view& rest)
{
    return eatString(rest) && eat(rest, ":") && eatValue(rest);
}

/// True when the whole text is one flat object with at least one member.
// uses-cert: stamp GOLD 697C-668B-2DBE-7294
inline bool isFlatJsonObject(std::string_view text)
{
    if (!eat(text, "{") || !eatMember(text)) {
        return false;
    }
    while (eat(text, ",")) {
        if (!eatMember(text)) {
            return false;
        }
    }
    return text == "}";
}

}  // namespace ble_maint_test
