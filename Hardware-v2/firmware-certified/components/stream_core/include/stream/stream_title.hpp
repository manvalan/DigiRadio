// uses-cert: stamp-file GOLD BE17-4950-8525-C1F4
/// @file
/// The title of the song a station announces.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "stream/stream_constants.hpp"

namespace stream {

/// At most kMaxTitleBytes of UTF-8, with no control character, cut between
/// two characters.
// uses-cert: stamp GOLD 63A8-4FD8-BCD5-4F8A
class StreamTitle {
public:
    /// No title.
    StreamTitle() noexcept = default;

    /// The title written by the bytes of a station: control characters are
    /// left out, a byte that is no UTF-8 shows as '?'.
    [[nodiscard]] static StreamTitle fromBytes(std::string_view raw) noexcept;

    /// The UTF-8 bytes.
    [[nodiscard]] std::string_view text() const noexcept;

    /// Whether there is nothing to show.
    [[nodiscard]] bool empty() const noexcept;

    /// Same text.
    [[nodiscard]] bool operator==(const StreamTitle& other) const noexcept;

private:
    std::array<char, kMaxTitleBytes> chars_{};
    std::size_t size_ = 0;
};

}  // namespace stream
