// uses-cert: stamp-file GOLD DEC5-84FF-B558-E0C9
/// @file
/// Seam over the task that completes the long operations of the API.
#pragma once

#include <expected>

#include "api/long_endpoint.hpp"
#include "api/port_failure.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/deferred_exchange.hpp"

namespace net_shell {

/// One request to complete. The endpoint and the exchange must live until
/// the work is done.
// uses-cert: stamp GOLD 4D83-5F6C-CE13-399C
struct LongWork {
    /// Endpoint that completes the request.
    api::ILongEndpoint& endpoint;
    /// Where the answer goes; the worker releases it.
    boot_shell::IDeferredExchange& exchange;
    /// The request, already admitted by the endpoint.
    boot::HttpRequest request;
};

/// Completes one work at a time.
// uses-cert: stamp GOLD 4D2A-3CAD-3DD9-3BD8
class ILongWorker {
public:
    /// Lets the concrete worker release its resources.
    virtual ~ILongWorker() = default;

    /// Takes the work, or answers Busy while another one runs; the exchange
    /// of a refused work stays with the caller. It never blocks.
    [[nodiscard]] virtual std::expected<void, api::PortFailure> submit(
        const LongWork& work) = 0;
};

}  // namespace net_shell
