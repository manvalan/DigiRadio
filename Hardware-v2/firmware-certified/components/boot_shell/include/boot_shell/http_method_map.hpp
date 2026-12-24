// uses-cert: stamp-file GOLD F2AE-B1F7-9367-9CCA
/// @file
/// Mapping of the request methods to the values an HTTP server uses for them.
/// It names no ESP-IDF type, so the host tests cover it.
#pragma once

#include "boot/http_types.hpp"

namespace boot_shell {

/// The values one server library uses for the request methods.
// uses-cert: stamp GOLD 0A73-B5B8-0DDA-F940
template <typename Value>
struct HttpMethodValues {
    /// Value of GET.
    Value get;
    /// Value of POST.
    Value post;
    /// Value of PUT.
    Value put;
    /// Value of DELETE.
    Value remove;
};

/// The server's value of the method. A value outside the enumeration maps to
/// GET, the method that changes nothing.
template <typename Value>
// uses-cert: stamp GOLD 0C04-D338-19A0-09DE
constexpr Value methodValue(boot::HttpMethod method,
                            const HttpMethodValues<Value>& values)
{
    switch (method) {
    case boot::HttpMethod::Post:
        return values.post;
    case boot::HttpMethod::Put:
        return values.put;
    case boot::HttpMethod::Delete:
        return values.remove;
    case boot::HttpMethod::Get:
        break;
    }
    return values.get;
}

}  // namespace boot_shell
