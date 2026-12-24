// uses-cert: stamp-file GOLD 36D1-9460-8D02-42EB
/// @file
/// Tokens, whitespace and literal words.

#include <algorithm>

#include "core/json_constants.hpp"
#include "scan.hpp"

namespace core::json::detail {

// uses-cert: stamp GOLD 4D5D-20DA-3032-D25F
std::unexpected<SyntaxError> refusal(std::string_view rest)
{
    return std::unexpected(rest.empty() ? SyntaxError::Truncated
                                        : SyntaxError::Unexpected);
}

// uses-cert: stamp GOLD 2568-0454-BD23-8957
Step expectToken(std::string_view &rest, char token)
{
    if (!rest.starts_with(token)) {
        return refusal(rest);
    }
    rest.remove_prefix(1);
    return {};
}

// uses-cert: stamp GOLD C59B-420E-D006-208C
void skipWhitespace(std::string_view &rest)
{
    rest.remove_prefix(
        std::min(rest.find_first_not_of(kWhitespace), rest.size()));
}

// uses-cert: stamp GOLD FF33-21B3-1BBB-20AB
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
