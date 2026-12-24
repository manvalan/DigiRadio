// uses-cert: stamp-file GOLD 407D-F373-3AB9-06BC
/// @file
/// The one-letter escapes of a JSON string.
#pragma once

#include <array>

namespace api {

/// A letter after the backslash and the character it stands for.
// uses-cert: stamp GOLD F48D-C1FC-92B3-6496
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
