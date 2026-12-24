// uses-cert: stamp-file GOLD A44F-9CB4-E96F-E779
/// @file
/// Objects, arrays and the choice of what a value is.

#include "value_scanner.hpp"

#include "core/json_constants.hpp"

namespace core::json::detail {

namespace {

/// Moves past a value that holds no other value.
// uses-cert: stamp GOLD E7EC-A9C6-8D5D-207F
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

// uses-cert: stamp GOLD B755-69C9-7DEC-3534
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

// uses-cert: stamp GOLD 1CC7-C95F-EDD5-7E6B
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

// uses-cert: stamp GOLD 7614-86F0-C957-E03E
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

// uses-cert: stamp GOLD C50D-1BA6-743B-B2B2
Step ValueScanner::item(char close, std::string_view written)
{
    return close == kObjectClose ? member(written) : value();
}

// uses-cert: stamp GOLD 61D4-CFA3-79FE-B445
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

// uses-cert: stamp GOLD B814-F0E9-648A-C064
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
