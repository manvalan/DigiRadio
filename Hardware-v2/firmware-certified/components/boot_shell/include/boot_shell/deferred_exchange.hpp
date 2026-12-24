// uses-cert: stamp-file GOLD 0EF9-CE50-5012-7349
/// @file
/// Seam over the requests the HTTP server keeps open, to be answered later
/// from another task.
#pragma once

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// One request held open. Whoever holds it must call release() exactly
/// once, answered or not: it gives the socket back to the server.
// uses-cert: stamp GOLD 1017-C3AD-04F5-B5AC
class IDeferredExchange {
public:
    /// Lets the concrete exchange release its resources.
    virtual ~IDeferredExchange() = default;

    /// Sends the answer. It fails when the client has gone.
    [[nodiscard]] virtual EspResult<void> reply(
        const boot::HttpResponse& response) = 0;

    /// Ends the request. The exchange must not be used afterwards.
    virtual void release() noexcept = 0;
};

/// Makes a request of the server outlive its handler.
// uses-cert: stamp GOLD CE44-D333-7A9E-D8B1
class IDeferringApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IDeferringApi() = default;

    /// Holds the request of the exchange open. When it succeeds, the handler
    /// must answer only through the returned exchange.
    [[nodiscard]] virtual EspResult<IDeferredExchange*> defer(
        IEspHttpExchange& exchange) = 0;
};

/// Answers a held request and releases it, whether or not the answer could
/// be sent: a client that has gone has nothing left to be told.
void replyAndRelease(IDeferredExchange& exchange,
                     const boot::HttpResponse& response);

}  // namespace boot_shell
