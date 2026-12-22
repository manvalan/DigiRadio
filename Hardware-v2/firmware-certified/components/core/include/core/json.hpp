// uses-cert: stamp-file GOLD AC9C-D948-E756-5248
/// @file
/// Recogniser of one JSON value (RFC 8259): no allocation, no I/O.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

#include "core/json_ranges.hpp"
#include "core/quantity.hpp"

namespace core::json {

/// How large a text may be.
// uses-cert: stamp GOLD 55C5-1672-E0FA-3069
struct Limits {
    /// Longest text, whitespace included.
    Size<bytes> maxBytes;
    /// Containers that may be open at once.
    NestingDepth depth;
    /// Members of each object and elements of each array.
    MemberCount members;
};

/// Why a text was refused.
enum class SyntaxError : std::uint8_t {
    /// The text ends before the value does.
    Truncated,
    /// A character that the grammar does not allow where it stands.
    Unexpected,
    /// An unknown or malformed escape, a null character or half of a
    /// surrogate pair.
    BadEscape,
    /// Bytes of a string that are not well-formed UTF-8.
    BadUtf8,
    /// More containers open than the limit.
    TooDeep,
    /// The text or a container is larger than its limit.
    TooLarge,
    /// An object names the same member twice.
    DuplicateKey
};

/// Accepts exactly one complete value of any type, with whitespace around
/// it, within the limits. The first fault met decides the error.
[[nodiscard]] std::expected<void, SyntaxError> recognize(
    std::string_view text, const Limits &limits);

}  // namespace core::json
