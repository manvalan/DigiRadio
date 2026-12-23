// uses-cert: stamp-file GOLD A7ED-ECAE-6F1A-3793
/// @file
/// Port that reads a file of the release site.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "api/release_types.hpp"

namespace api {

/// Why the site gave no file.
enum class SiteFetchError : std::uint8_t {
    /// No connection, a certificate that does not verify, or a broken body.
    Unreachable,
    /// A status other than 200 that is not a redirect.
    HttpStatus,
    /// A redirect: none is followed.
    Redirected,
    /// The body filled the buffer.
    TooLarge,
    /// No whole answer within the deadline.
    Timeout
};

/// Reads from the release site. It may block on the network.
// uses-cert: stamp GOLD ECDE-098E-5880-C236
class ISiteFetch {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISiteFetch() = default;

    /// The body of the URL, inside the buffer of the caller. A body that
    /// fills the buffer is TooLarge: the buffer is one byte longer than the
    /// longest body the caller accepts.
    [[nodiscard]] virtual std::expected<std::span<const std::byte>,
                                        SiteFetchError>
    fetch(const SiteUrl& url, std::span<std::byte> buffer) const = 0;
};

}  // namespace api
