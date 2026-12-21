// uses-cert: stamp-file GOLD 2E7B-C96D-8BA2-21EF
/// @file
/// Reader of a flat JSON object whose values are all strings.
#pragma once

#include <expected>
#include <string>
#include <string_view>
#include <vector>

namespace ble_maint {

/// The text is not a flat object of strings that this reader accepts.
enum class JsonError {
    /// Anything outside the accepted shape, with no detail on purpose: the
    /// text may hold a secret.
    Malformed,
};

/// One member of a flat object.
// uses-cert: stamp GOLD BDF7-542D-EB12-43E3
struct JsonField {
    /// Name of the member, escapes resolved.
    std::string key;
    /// Value of the member, escapes resolved.
    std::string value;
};

/// Reads `{"key":"value", ...}`: only string values, only the escapes \" and
/// \\, no nesting, no duplicate key, nothing after the closing brace.
[[nodiscard]] std::expected<std::vector<JsonField>, JsonError> parseFlatObject(
    std::string_view text);

}  // namespace ble_maint
