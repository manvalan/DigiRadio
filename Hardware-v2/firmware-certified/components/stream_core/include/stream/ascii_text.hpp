// uses-cert: stamp-file GOLD 6465-0B33-BE3F-FEF1
/// @file
/// Reading of the ASCII texts of headers, URLs and playlists.
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace stream {

/// Whether the two texts are the same, the case of the letters aside.
[[nodiscard]] bool equalsIgnoringCase(std::string_view left,
                                      std::string_view right) noexcept;

/// Whether the text begins with the prefix, the case of the letters aside.
[[nodiscard]] bool startsWithIgnoringCase(std::string_view text,
                                          std::string_view prefix) noexcept;

/// The text without the blanks around it.
[[nodiscard]] std::string_view trimmed(std::string_view text) noexcept;

/// The number the digits write; nothing when the text is empty, holds
/// anything but digits or does not fit.
[[nodiscard]] std::optional<std::uint32_t> decimal(
    std::string_view digits) noexcept;

}  // namespace stream
