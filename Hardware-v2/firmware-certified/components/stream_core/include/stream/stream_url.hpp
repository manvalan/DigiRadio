// uses-cert: stamp-file GOLD E012-EEC7-8DC3-9367
/// @file
/// The URL of a station: parsed once, valid ever after.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string_view>

#include "stream/stream_constants.hpp"

namespace stream {

/// Why a text is no URL of a station.
enum class UrlError : std::uint8_t {
    /// Shorter than kMinUrlBytes or longer than kMaxUrlBytes.
    Length,
    /// A space, a control character or a byte outside ASCII.
    Character,
    /// Neither http nor https.
    Scheme,
    /// No host.
    Host,
    /// A port that is not a number from 1 to 65535.
    Port,
    /// A user or a password before the host: the URL is kept and shown,
    /// so it must hold no secret.
    Credentials,
};

/// How the bytes of a station travel.
enum class UrlSecurity : std::uint8_t {
    /// http.
    Plain,
    /// https.
    Tls,
};

/// A http or https URL that is valid by construction. Only host() may be
/// written in a log or in the health: the rest may hold secrets.
// uses-cert: stamp GOLD 3F52-C6EF-4700-7597
class StreamUrl {
public:
    /// Parses the text; refuses it with the first reason found.
    [[nodiscard]] static std::expected<StreamUrl, UrlError> parse(
        std::string_view text) noexcept;

    /// The whole URL, for the fetch and the settings only.
    [[nodiscard]] std::string_view text() const noexcept;

    /// The host, without user, password and port.
    [[nodiscard]] std::string_view host() const noexcept;

    /// Whether the URL asks for TLS.
    [[nodiscard]] UrlSecurity secure() const noexcept;

    /// Same text.
    [[nodiscard]] bool operator==(const StreamUrl& other) const noexcept;

private:
    /// Where the host stands in the text, and the security of the scheme.
    // uses-cert: stamp GOLD AF34-9E60-B840-8821
    struct Layout {
        std::size_t hostBegin;
        std::size_t hostSize;
        UrlSecurity security;
    };

    StreamUrl(std::string_view validText, Layout layout) noexcept;

    std::array<char, kMaxUrlBytes> chars_{};
    std::size_t size_;
    Layout layout_;
};

}  // namespace stream
