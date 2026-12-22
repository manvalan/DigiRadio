// uses-cert: stamp-file GOLD A121-0DA5-8AFB-68F0
/// @file
/// Tokens, whitespace and literal words.

#include <algorithm>

#include "core/json_constants.hpp"
#include "scan.hpp"

namespace core::json::detail {

// uses-cert: stamp GOLD 24E7-AA5A-357A-6856
std::unexpected<SyntaxError> refusal(std::string_view rest)
{
    return std::unexpected(rest.empty() ? SyntaxError::Truncated
                                        : SyntaxError::Unexpected);
}

// uses-cert: stamp GOLD 2CCA-595B-D67D-1B3C
Step expectToken(std::string_view &rest, char token)
{
    if (!rest.starts_with(token)) {
        return refusal(rest);
    }
    rest.remove_prefix(1);
    return {};
}

// uses-cert: stamp GOLD F0E8-09D7-8A6B-F1A9
void skipWhitespace(std::string_view &rest)
{
    rest.remove_prefix(
        std::min(rest.find_first_not_of(kWhitespace), rest.size()));
}

// uses-cert: stamp GOLD 50D0-279F-85DC-3878
Step scanWord(std::string_view &rest)
{
    for (const std::string_view word : kWords) {
        if (rest.starts_with(word)) {
            rest.remove_prefix(word.size());
            return {};
        }
        if (word.starts_with(rest)) {
            return std::unexpected(SyntaxError::Truncated);
        }
    }
    return std::unexpected(SyntaxError::Unexpected);
}

}  // namespace core::json::detail
