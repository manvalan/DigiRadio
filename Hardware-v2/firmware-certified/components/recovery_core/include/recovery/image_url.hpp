// uses-cert: stamp-file GOLD D528-9342-7B84-9CD2
/// @file
/// The address of a recovery image.
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace recovery {

/// An HTTPS address of a file of the release folder of the site. No other
/// scheme, host, user or port can be built, nor a path that climbs out.
// uses-cert: stamp GOLD A351-BAF3-2506-D6F9
class ImageUrl {
public:
    /// The address of the text, unless it breaks a rule.
    [[nodiscard]] static std::optional<ImageUrl> parse(std::string_view text);

    /// The whole address.
    // uses-cert: stamp GOLD 1D3F-3C8D-418C-C2F1
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

    /// Same address.
    [[nodiscard]] bool operator==(const ImageUrl&) const = default;

private:
    /// Keeps an address already checked by parse().
    explicit ImageUrl(std::string text);

    std::string text_;
};

}  // namespace recovery
