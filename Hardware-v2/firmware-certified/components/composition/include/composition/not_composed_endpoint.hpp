// uses-cert: stamp-file GOLD 2249-4367-244F-3EAF
/// @file
/// The answer of a route whose part this image does not compose yet.
#pragma once

#include "boot/endpoint.hpp"

namespace composition {

/// Answers every request with 503 and {"error":"not_composed"}: the route
/// table is whole, but the part behind this route comes in a later stage.
/// It reads nothing and changes nothing.
// uses-cert: stamp GOLD AEAE-F23F-5EE4-48FE
class NotComposedEndpoint final : public boot::IEndpoint {
public:
    /// 503 not_composed, whatever the request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;
};

}  // namespace composition
