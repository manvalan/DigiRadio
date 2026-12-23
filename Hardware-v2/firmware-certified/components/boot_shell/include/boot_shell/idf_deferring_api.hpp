// uses-cert: stamp-file GOLD 218B-415C-245D-BFF4
/// @file
/// ESP-IDF implementation of the held requests. Compiled for the target
/// only.
#pragma once

#include "boot_shell/deferred_exchange.hpp"
#include "boot_shell/idf_http_exchange.hpp"

namespace boot_shell {

/// The copy of a request the server keeps for an asynchronous answer. It is
/// allocated by defer() and destroys itself in release(); the server bounds
/// their number by its open sockets.
// uses-cert: stamp GOLD 777E-9CC9-6736-BC20
class IdfDeferredExchange final : public IDeferredExchange {
public:
    /// Takes the copy made by the server.
    explicit IdfDeferredExchange(httpd_req* copy) noexcept;

    /// Sends the answer on the copy.
    [[nodiscard]] EspResult<void> reply(
        const boot::HttpResponse& response) override;

    /// Completes the asynchronous request and destroys this object.
    void release() noexcept override;

private:
    httpd_req* copy_;
};

/// Holds requests through the asynchronous handlers of the server.
// uses-cert: stamp GOLD D9C9-9F9F-3088-A768
class IdfDeferringApi final : public IDeferringApi {
public:
    /// Copies the request. The exchange must be the one of the ESP-IDF
    /// server, the only one that exists on the target.
    [[nodiscard]] EspResult<IDeferredExchange*> defer(
        IEspHttpExchange& exchange) override;
};

}  // namespace boot_shell
