// uses-cert: stamp-file GOLD 9F5A-1FE1-6DB3-E08C
/// @file
/// Objects, arrays and the choice of what a value is.

#include "value_scanner.hpp"

#include "core/json_constants.hpp"

namespace core::json::detail {

namespace {

/// Moves past a value that holds no other value.
// uses-cert: stamp GOLD 5794-D970-B874-D2B2
Step scalar(std::string_view &rest)
{
    if (rest.empty()) {
        return refusal(rest);
    }
    if (rest.front() == kQuote) {
        return scanString(rest).transform([](std::string_view) {});
    }
    if (rest.front() == '-' || kDecimalDigits.contains(rest.front())) {
        return scanNumber(rest);
    }
    return scanWord(rest);
}

}  // namespace

// uses-cert: stamp GOLD 1913-F759-95FF-2ADA
Step ValueScanner::value()
{
    if (rest_.starts_with(kObjectOpen)) {
        return container(kObjectClose);
    }
    if (rest_.starts_with(kArrayOpen)) {
        return container(kArrayClose);
    }
    return scalar(rest_);
}

// uses-cert: stamp GOLD A71D-2054-9956-2A63
Step ValueScanner::container(char close)
{
    if (open_ == limits_.depth.value()) {
        return std::unexpected(SyntaxError::TooDeep);
    }
    rest_.remove_prefix(1);
    skipWhitespace(rest_);
    const OpenContainer counted(open_);
    return items(close);
}

// uses-cert: stamp GOLD 27F1-8A89-C1CA-5056
Step ValueScanner::items(char close)
{
    if (rest_.starts_with(close)) {
        rest_.remove_prefix(1);
        return {};
    }
    const std::string_view written = rest_;
    for (std::uint16_t read = 0; read < limits_.members.value(); ++read) {
        const auto next = item(close, written).and_then(
            [this, close] { return afterItem(close); });
        if (!next) {
            return std::unexpected(next.error());
        }
        if (*next == After::End) {
            return {};
        }
    }
    return std::unexpected(SyntaxError::TooLarge);
}

// uses-cert: stamp GOLD 9B2A-003E-8C81-A454
Step ValueScanner::item(char close, std::string_view written)
{
    return close == kObjectClose ? member(written) : value();
}

// uses-cert: stamp GOLD 8135-2F8F-13EB-DCE0
Step ValueScanner::member(std::string_view written)
{
    const std::string_view before =
        written.substr(0, written.size() - rest_.size());
    const auto name = scanString(rest_);
    if (!name) {
        return std::unexpected(name.error());
    }
    if (isNameUsed(before, *name)) {
        return std::unexpected(SyntaxError::DuplicateKey);
    }
    skipWhitespace(rest_);
    return expectToken(rest_, kNameSeparator).and_then([this] {
        skipWhitespace(rest_);
        return value();
    });
}

// uses-cert: stamp GOLD 558D-350A-212B-276C
std::expected<After, SyntaxError> ValueScanner::afterItem(char close)
{
    skipWhitespace(rest_);
    if (rest_.starts_with(close)) {
        rest_.remove_prefix(1);
        return After::End;
    }
    return expectToken(rest_, kItemSeparator).transform([this] {
        skipWhitespace(rest_);
        return After::Another;
    });
}

}  // namespace core::json::detail
