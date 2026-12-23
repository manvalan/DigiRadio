// uses-cert: stamp-file GOLD C79F-D3DF-5A09-76A0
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
// uses-cert: stamp GOLD BE6D-5872-C94C-095F
struct SiteAsked {
    /// Keeps one question.
    // uses-cert: stamp GOLD 4A37-5CE3-EEE0-A08C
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
// uses-cert: stamp GOLD E0A7-4E4E-4150-013D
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
        // uses-cert: stamp GOLD 0841-08D0-3A07-BAD2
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
