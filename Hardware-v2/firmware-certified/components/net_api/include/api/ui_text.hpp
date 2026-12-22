// uses-cert: stamp-file GOLD 7D23-E3FA-9A12-E273
/// @file
/// Text shown to the listener.
#pragma once

#include <string>
#include <string_view>

namespace api {

/// UTF-8 text to show: a title, an artist, a label. Its producer makes it
/// valid UTF-8; empty means there is nothing to show.
// uses-cert: stamp GOLD 3570-9EBD-CE64-897C
class UiText {
public:
    /// Nothing to show.
    UiText() = default;

    /// Keeps a copy of the UTF-8 bytes.
    // uses-cert: stamp GOLD 44BD-F566-ABFF-ACB5
    explicit UiText(std::string_view utf8) : utf8_(utf8) {}

    /// The bytes, valid while the text lives.
    // uses-cert: stamp GOLD F491-ED3D-B5D1-5F88
    [[nodiscard]] std::string_view view() const noexcept { return utf8_; }

    /// Whether there is nothing to show.
    // uses-cert: stamp GOLD 0427-C477-113B-1BAF
    [[nodiscard]] bool empty() const noexcept { return utf8_.empty(); }

    /// Same bytes.
    [[nodiscard]] bool operator==(const UiText&) const = default;

private:
    std::string utf8_;
};

}  // namespace api
