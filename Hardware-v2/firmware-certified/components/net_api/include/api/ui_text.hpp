// uses-cert: stamp-file GOLD C157-20B5-32A7-7ECD
/// @file
/// Text shown to the listener.
#pragma once

#include <string>
#include <string_view>

namespace api {

/// UTF-8 text to show: a title, an artist, a label. Its producer makes it
/// valid UTF-8; empty means there is nothing to show.
// uses-cert: stamp GOLD F55B-6D98-0E87-622A
class UiText {
public:
    /// Nothing to show.
    UiText() = default;

    /// Keeps a copy of the UTF-8 bytes.
    // uses-cert: stamp GOLD 629C-CE87-00B5-A332
    explicit UiText(std::string_view utf8) : utf8_(utf8) {}

    /// The bytes, valid while the text lives.
    // uses-cert: stamp GOLD 13C8-9820-D2ED-6A39
    [[nodiscard]] std::string_view view() const noexcept { return utf8_; }

    /// Whether there is nothing to show.
    // uses-cert: stamp GOLD 690A-C4F1-0D46-6AC5
    [[nodiscard]] bool empty() const noexcept { return utf8_.empty(); }

    /// Same bytes.
    [[nodiscard]] bool operator==(const UiText&) const = default;

private:
    std::string utf8_;
};

}  // namespace api
