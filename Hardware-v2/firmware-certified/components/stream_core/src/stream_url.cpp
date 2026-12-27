// uses-cert: stamp-file GOLD BBCC-2655-E12C-3908
/// @file
/// Parsing of the URL of a station: scheme, authority, host and port.

#include "stream/stream_url.hpp"

#include <algorithm>

#include "stream/ascii_text.hpp"

namespace stream {

namespace {

/// The scheme a URL starts with.
// uses-cert: stamp GOLD 7C8C-224A-5327-8E8A
struct Scheme {
    std::size_t bytes;
    UrlSecurity security;
};

// uses-cert: stamp GOLD 8212-4720-895D-E50D
bool isUrlByte(char character) noexcept
{
    const auto value = static_cast<unsigned char>(character);
    return value >= kFirstUrlByte && value <= kLastUrlByte;
}

// uses-cert: stamp GOLD D191-24E4-2E13-09CD
std::expected<void, UrlError> checkBytes(std::string_view text) noexcept
{
    if (text.size() < kMinUrlBytes || text.size() > kMaxUrlBytes) {
        return std::unexpected(UrlError::Length);
    }
    if (!std::ranges::all_of(text, isUrlByte)) {
        return std::unexpected(UrlError::Character);
    }
    return {};
}

// uses-cert: stamp GOLD 9C91-E0E6-159F-F159
std::expected<Scheme, UrlError> schemeOf(std::string_view text) noexcept
{
    if (startsWithIgnoringCase(text, kPlainScheme)) {
        return Scheme{kPlainScheme.size(), UrlSecurity::Plain};
    }
    if (startsWithIgnoringCase(text, kTlsScheme)) {
        return Scheme{kTlsScheme.size(), UrlSecurity::Tls};
    }
    return std::unexpected(UrlError::Scheme);
}

/// Host and port of the URL, without user and password.
// uses-cert: stamp GOLD 4CFF-4DED-681B-5CD2
std::string_view hostAndPort(std::string_view afterScheme) noexcept
{
    const std::string_view authority = afterScheme.substr(
        0, afterScheme.find_first_of(kAuthorityEnds));
    const std::size_t at = authority.rfind('@');
    return at == std::string_view::npos ? authority
                                        : authority.substr(at + 1);
}

/// The host alone; empty when the authority names none.
// uses-cert: stamp GOLD 1CB8-0416-1B1D-CE25
std::string_view hostIn(std::string_view authority) noexcept
{
    if (!authority.starts_with('[')) {
        return authority.substr(0, authority.find(':'));
    }
    const std::size_t close = authority.find(']');
    if (close == std::string_view::npos || close + 1 <= kBracketBytes) {
        return {};
    }
    return authority.substr(0, close + 1);
}

/// Whether what follows the host is nothing or a valid port.
// uses-cert: stamp GOLD E080-349E-F18D-86B3
bool isPortPart(std::string_view rest) noexcept
{
    if (rest.empty()) {
        return true;
    }
    const auto port = decimal(rest.substr(1));
    return rest.front() == ':' && port && *port >= kMinPort &&
           *port <= kMaxPort;
}

// uses-cert: stamp GOLD F622-DA40-3A13-746A
std::expected<std::string_view, UrlError> checkedHost(
    std::string_view afterScheme) noexcept
{
    const std::string_view authority = hostAndPort(afterScheme);
    const std::string_view host = hostIn(authority);
    if (host.empty()) {
        return std::unexpected(UrlError::Host);
    }
    if (!isPortPart(authority.substr(host.size()))) {
        return std::unexpected(UrlError::Port);
    }
    return host;
}

}  // namespace

// uses-cert: stamp GOLD 4CAA-5B54-9EB2-57CF
std::expected<StreamUrl, UrlError> StreamUrl::parse(
    std::string_view text) noexcept
{
    const auto bytes = checkBytes(text);
    if (!bytes) {
        return std::unexpected(bytes.error());
    }
    const auto scheme = schemeOf(text);
    if (!scheme) {
        return std::unexpected(scheme.error());
    }
    const auto host = checkedHost(text.substr(scheme->bytes));
    if (!host) {
        return std::unexpected(host.error());
    }
    const auto begin = static_cast<std::size_t>(host->data() - text.data());
    return StreamUrl(text, {begin, host->size(), scheme->security});
}

// uses-cert: stamp GOLD 01F7-3B71-231D-2C38
StreamUrl::StreamUrl(std::string_view validText, Layout layout) noexcept
    : size_(validText.size()), layout_(layout)
{
    std::ranges::copy(validText, chars_.begin());
}

// uses-cert: stamp GOLD 88D1-9E76-7117-4348
std::string_view StreamUrl::text() const noexcept
{
    return std::string_view(chars_.data(), size_);
}

// uses-cert: stamp GOLD 6B92-7C31-1C01-C7A8
std::string_view StreamUrl::host() const noexcept
{
    return text().substr(layout_.hostBegin, layout_.hostSize);
}

// uses-cert: stamp GOLD 9C6D-56D4-D94D-AA7F
UrlSecurity StreamUrl::secure() const noexcept { return layout_.security; }

// uses-cert: stamp GOLD C7C4-7100-4CC4-8B80
bool StreamUrl::operator==(const StreamUrl& other) const noexcept
{
    return text() == other.text();
}

}  // namespace stream
