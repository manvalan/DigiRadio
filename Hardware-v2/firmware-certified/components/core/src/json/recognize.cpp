// uses-cert: stamp-file GOLD 787C-84AB-BBC0-C800
/// @file
/// One value within its limits, and nothing after it.

#include "core/json.hpp"

#include "core/json_constants.hpp"
#include "core/text_size.hpp"
#include "scan.hpp"

namespace core::json {

namespace {

/// Moves past one value.
// uses-cert: stamp GOLD DE29-B600-1DD0-77CF
detail::Step scanValue(std::string_view &rest)
{
    if (rest.empty()) {
        return detail::refusal(rest);
    }
    if (rest.front() == kQuote) {
        return detail::scanString(rest).transform([](std::string_view) {});
    }
    if (rest.front() == '-' || kDecimalDigits.contains(rest.front())) {
        return detail::scanNumber(rest);
    }
    return detail::scanWord(rest);
}

}  // namespace

// uses-cert: stamp GOLD 5A1A-EC6E-74DD-7549
std::expected<void, SyntaxError> recognize(std::string_view text,
                                           const Limits &limits)
{
    if (sizeOf(text) > limits.maxBytes) {
        return std::unexpected(SyntaxError::TooLarge);
    }
    detail::skipWhitespace(text);
    return scanValue(text).and_then([&text]() -> detail::Step {
        detail::skipWhitespace(text);
        if (!text.empty()) {
            return std::unexpected(SyntaxError::Unexpected);
        }
        return {};
    });
}

}  // namespace core::json
