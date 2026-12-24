// uses-cert: stamp-file GOLD 2C49-C589-2E53-F1ED
/// @file
/// Lists the members of a rendered card, for the tests of the reserved
/// names.
#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

namespace boot_test {

/// Position of the quote that closes the JSON string opened at `open`.
// uses-cert: stamp GOLD 6FC6-EE6F-C776-E014
inline std::size_t closingQuote(std::string_view json, std::size_t open)
{
    std::size_t at = open + 1;
    while (at < json.size() && json[at] != '"') {
        at += json[at] == '\\' ? 2 : 1;
    }
    return at;
}

/// How a character outside a string changes the nesting depth.
// uses-cert: stamp GOLD D8A1-E7E1-0EC8-603F
inline int depthStep(char symbol)
{
    if (symbol == '{' || symbol == '[') {
        return 1;
    }
    return symbol == '}' || symbol == ']' ? -1 : 0;
}

/// Names of the members of the outermost object of a JSON text written
/// without spaces, in their order. Nested members are not listed.
// uses-cert: stamp GOLD 71E2-6739-C237-8ADF
inline std::vector<std::string_view> memberNames(std::string_view json)
{
    std::vector<std::string_view> names;
    int depth = 0;
    for (std::size_t at = 0; at < json.size(); ++at) {
        depth += depthStep(json[at]);
        if (json[at] != '"') {
            continue;
        }
        const std::size_t end = closingQuote(json, at);
        if (depth == 1 && json.substr(end + 1).starts_with(':')) {
            names.push_back(json.substr(at + 1, end - at - 1));
        }
        at = end;
    }
    return names;
}

}  // namespace boot_test
