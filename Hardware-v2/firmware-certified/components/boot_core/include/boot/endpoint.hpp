// uses-cert: stamp-file GOLD 7439-5EFC-7A9D-8E2C
/// @file
/// Interface of one HTTP endpoint of the boot path.
#pragma once

#include "boot/http_types.hpp"

namespace boot {

/// One endpoint of the HTTP server. The handler answers a request with a
/// status and a body; a GET handler must change no state (see the health
/// endpoint, which has no access to the boot control).
// uses-cert: stamp GOLD 5AA3-21E1-7183-DE2B
class IEndpoint {
public:
    /// Lets the concrete endpoint release its resources.
    virtual ~IEndpoint() = default;

    /// Answers one request.
    [[nodiscard]] virtual HttpResponse handle(const HttpRequest& request) = 0;
};

}  // namespace boot
