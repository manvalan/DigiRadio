// uses-cert: stamp-file GOLD 3ED2-2407-E290-DB8F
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
// uses-cert: stamp GOLD 6BBB-7675-DB7C-8D2D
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

/// The value of the key, or null when the object has no such key. The
/// pointer stays valid as long as the fields do.
[[nodiscard]] const std::string* findValue(
    const std::vector<JsonField>& fields, std::string_view key);

}  // namespace ble_maint
