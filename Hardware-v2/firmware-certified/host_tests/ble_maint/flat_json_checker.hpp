// uses-cert: stamp-file GOLD C748-200B-E66D-2BF8
/// @file
/// A small strict reader of one flat JSON object, to prove that the status is
/// whole: strings closed and without escapes, plain numbers and literals.
#pragma once

#include <algorithm>
#include <cctype>
#include <string_view>

namespace ble_maint_test {

/// Drops the token from the start of the text; false when it is not there.
// uses-cert: stamp GOLD 3625-4891-CD7B-C9C2
inline bool eat(std::string_view& rest, std::string_view token)
{
    if (!rest.starts_with(token)) {
        return false;
    }
    rest.remove_prefix(token.size());
    return true;
}

/// Drops one quoted string of printable characters.
// uses-cert: stamp GOLD 1F6C-AED9-F0CB-8FD6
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
// uses-cert: stamp GOLD 76AF-188D-BD8F-9549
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
// uses-cert: stamp GOLD 4F9B-2C6D-BC13-7A57
inline bool eatValue(std::string_view& rest)
{
    if (rest.starts_with('"')) {
        return eatString(rest);
    }
    return eat(rest, "true") || eat(rest, "false") || eat(rest, "null") ||
           eatNumber(rest);
}

/// Drops one member: name, colon and value.
// uses-cert: stamp GOLD C6B7-5A1D-89E9-96FC
inline bool eatMember(std::string_view& rest)
{
    return eatString(rest) && eat(rest, ":") && eatValue(rest);
}

/// True when the whole text is one flat object with at least one member.
// uses-cert: stamp GOLD 9483-2BF5-4E35-F677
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
