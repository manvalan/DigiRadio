// uses-cert: stamp-file GOLD 28D6-E199-B151-B326
/// @file
/// An endpoint whose answer takes too long for the HTTP server task.
#pragma once

#include <optional>

#include "boot/http_types.hpp"

namespace api {

/// An endpoint split in two: what can be refused at once, on the server
/// task, and the operation that completes later, on the long worker.
// uses-cert: stamp GOLD A8BD-52B8-3BAE-FBC4
class ILongEndpoint {
public:
    /// Lets the concrete endpoint release its resources.
    virtual ~ILongEndpoint() = default;

    /// The answer that stops the request before the operation, such as 403
    /// or 400; nothing when it may go on. It must not block.
    [[nodiscard]] virtual std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const = 0;

    /// Runs the operation of a request that was not refused and answers it.
    /// It may block up to the deadline it gives its port, and runs on the
    /// long worker task.
    [[nodiscard]] virtual boot::HttpResponse complete(
        const boot::HttpRequest& request) = 0;
};

}  // namespace api
