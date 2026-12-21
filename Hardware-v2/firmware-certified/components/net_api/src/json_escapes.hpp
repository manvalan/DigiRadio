// uses-cert: stamp-file GOLD 4C48-A422-9B97-F9EE
/// @file
/// The one-letter escapes of a JSON string.
#pragma once

#include <array>

namespace api {

/// A letter after the backslash and the character it stands for.
// uses-cert: stamp GOLD BB12-C735-A7CC-B5A1
struct JsonEscape {
    /// Letter written after the backslash.
    char letter;
    /// Character the escape stands for.
    char symbol;
};

/// Every one-letter escape.
constexpr std::array kJsonEscapes{
    JsonEscape{'"', '"'},  JsonEscape{'\\', '\\'}, JsonEscape{'/', '/'},
    JsonEscape{'n', '\n'}, JsonEscape{'t', '\t'},  JsonEscape{'r', '\r'},
    JsonEscape{'b', '\b'}, JsonEscape{'f', '\f'}};

}  // namespace api
