// uses-cert: stamp-file GOLD BD67-B272-D8F9-8E37
/// @file
/// The version a manifest gives to an image.
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace recovery {

/// A release name, vX.Y.Z or vX.Y.Z-suffix.
// uses-cert: stamp GOLD 2FE2-9EA6-720F-7439
class ImageVersion {
public:
    /// The version of the text, unless it is not of that form.
    [[nodiscard]] static std::optional<ImageVersion> parse(
        std::string_view text);

    /// The whole text.
    // uses-cert: stamp GOLD C2BE-644B-D138-1A32
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

    /// Same text.
    [[nodiscard]] bool operator==(const ImageVersion&) const = default;

private:
    /// Keeps a text already checked by parse().
    explicit ImageVersion(std::string text);

    std::string text_;
};

}  // namespace recovery
