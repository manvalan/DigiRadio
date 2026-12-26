// uses-cert: stamp-file GOLD 9904-BE67-328D-52AD
/// @file
/// The version a manifest gives to an image.
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace recovery {

/// A release name, vX.Y.Z or vX.Y.Z-suffix.
// uses-cert: stamp GOLD 300F-BBBC-D708-B03F
class ImageVersion {
public:
    /// The version of the text, unless it is not of that form.
    [[nodiscard]] static std::optional<ImageVersion> parse(
        std::string_view text);

    /// The whole text.
    // uses-cert: stamp GOLD 4022-3455-7A48-9FE0
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

    /// Same text.
    [[nodiscard]] bool operator==(const ImageVersion&) const = default;

private:
    /// Keeps a text already checked by parse().
    explicit ImageVersion(std::string text);

    std::string text_;
};

}  // namespace recovery
