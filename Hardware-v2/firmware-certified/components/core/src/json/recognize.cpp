// uses-cert: stamp-file GOLD 9B1F-175F-6331-5754
/// @file
/// One value within its limits, and nothing after it.

#include "core/json.hpp"

#include "core/text_size.hpp"
#include "value_scanner.hpp"

namespace core::json {

// uses-cert: stamp GOLD 1390-6AA1-828E-82BB
std::expected<void, SyntaxError> recognize(std::string_view text,
                                           const Limits &limits)
{
    if (sizeOf(text) > limits.maxBytes) {
        return std::unexpected(SyntaxError::TooLarge);
    }
    detail::skipWhitespace(text);
    detail::ValueScanner scanner(text, limits);
    return scanner.value().and_then([&scanner]() -> detail::Step {
        std::string_view after = scanner.rest();
        detail::skipWhitespace(after);
        if (!after.empty()) {
            return std::unexpected(SyntaxError::Unexpected);
        }
        return {};
    });
}

}  // namespace core::json
