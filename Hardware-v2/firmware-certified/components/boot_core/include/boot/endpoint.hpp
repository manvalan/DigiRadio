// uses-cert: stamp-file GOLD D42E-59C3-CFDE-2E79
/// @file
/// Interface of one HTTP endpoint of the boot path.
#pragma once

#include "boot/http_types.hpp"

namespace boot {

/// One endpoint of the HTTP server. The handler answers a request with a
/// status and a body; a GET handler must change no state (see the health
/// endpoint, which has no access to the boot control).
// uses-cert: stamp GOLD F94C-A9E0-6551-FAD9
class IEndpoint {
public:
    /// Lets the concrete endpoint release its resources.
    virtual ~IEndpoint() = default;

    /// Answers one request.
    [[nodiscard]] virtual HttpResponse handle(const HttpRequest& request) = 0;
};

}  // namespace boot
