// uses-cert: stamp-file GOLD 87A9-3F2F-836D-9A59
/// @file
/// A release site that answers with what the test chose.
#pragma once

#include <algorithm>
#include <cstddef>
#include <expected>
#include <optional>
#include <string>

#include "api/site_fetch.hpp"

namespace api_test {

/// What was last asked of the site.
// uses-cert: stamp GOLD 9968-814D-D7EF-E70F
struct SiteAsked {
    /// Keeps one question.
    // uses-cert: stamp GOLD 60F0-8DD2-291E-5946
    void note(const api::SiteUrl& asked, std::size_t room)
    {
        url = asked.text();
        capacity = room;
        ++times;
    }

    /// The URL asked.
    std::string url;
    /// The size of the buffer given.
    std::size_t capacity = 0;
    /// Questions so far.
    int times = 0;
};

/// Serves one body, or one failure, and keeps what was asked.
// uses-cert: stamp GOLD 703B-D77F-7EEC-E779
class FakeSiteFetch final : public api::ISiteFetch {
public:
    /// The body served.
    std::string body;
    /// The failure answered instead of the body.
    std::optional<api::SiteFetchError> failure;
    /// The last question.
    mutable SiteAsked asked;

    /// The body in the buffer; TooLarge when it fills it, as the port says.
    [[nodiscard]] std::expected<std::span<const std::byte>,
                                api::SiteFetchError>
        // uses-cert: stamp GOLD F738-3A41-0FCA-505F
        fetch(const api::SiteUrl& url,
          std::span<std::byte> buffer) const override
    {
        asked.note(url, buffer.size());
        if (failure) {
            return std::unexpected(*failure);
        }
        if (body.size() >= buffer.size()) {
            return std::unexpected(api::SiteFetchError::TooLarge);
        }
        const auto bytes = std::as_bytes(std::span(body));
        std::ranges::copy(bytes, buffer.begin());
        return buffer.first(body.size());
    }
};

}  // namespace api_test
