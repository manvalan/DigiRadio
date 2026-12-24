// uses-cert: stamp-file GOLD 5BB5-CA55-A53E-4F82
/// @file
/// The address of a recovery image.
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace recovery {

/// An HTTPS address of a file of the release folder of the site. No other
/// scheme, host, user or port can be built, nor a path that climbs out.
// uses-cert: stamp GOLD ACA0-8331-D62C-BDCD
class ImageUrl {
public:
    /// The address of the text, unless it breaks a rule.
    [[nodiscard]] static std::optional<ImageUrl> parse(std::string_view text);

    /// The whole address.
    // uses-cert: stamp GOLD 7E3A-4CA4-A026-5762
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

    /// Same address.
    [[nodiscard]] bool operator==(const ImageUrl&) const = default;

private:
    /// Keeps an address already checked by parse().
    explicit ImageUrl(std::string text);

    std::string text_;
};

}  // namespace recovery
