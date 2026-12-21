// uses-cert: stamp-file GOLD 95B1-131A-F75B-3654
/// @file
/// Mapping of the request methods to the values an HTTP server uses for them.
/// It names no ESP-IDF type, so the host tests cover it.
#pragma once

#include "boot/http_types.hpp"

namespace boot_shell {

/// The values one server library uses for the request methods.
// uses-cert: stamp GOLD E271-D2B7-6ED0-CD81
template <typename Value>
struct HttpMethodValues {
    /// Value of GET.
    Value get;
    /// Value of POST.
    Value post;
    /// Value of PUT.
    Value put;
};

/// The server's value of the method. A value outside the enumeration maps to
/// GET, the method that changes nothing.
template <typename Value>
// uses-cert: stamp GOLD B2FC-C7D0-A074-B27F
constexpr Value methodValue(boot::HttpMethod method,
                            const HttpMethodValues<Value>& values)
{
    switch (method) {
    case boot::HttpMethod::Post:
        return values.post;
    case boot::HttpMethod::Put:
        return values.put;
    case boot::HttpMethod::Get:
        break;
    }
    return values.get;
}

}  // namespace boot_shell
