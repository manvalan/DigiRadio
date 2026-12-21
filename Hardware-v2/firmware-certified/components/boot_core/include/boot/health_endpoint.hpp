// uses-cert: stamp-file GOLD 300D-B39B-5730-6B61
/// @file
/// Endpoint that reports the health card. A query only: it holds no boot
/// control, so reading the health can never confirm or reject an image.
#pragma once

#include "boot/endpoint.hpp"
#include "boot/health_source.hpp"
#include "boot/health_render.hpp"
#include "boot/http_types.hpp"

namespace boot {

/// Answers GET with the health card rendered from a read-only source.
// uses-cert: stamp GOLD 5CAA-1F5D-15A6-2867
class HealthEndpoint : public IEndpoint {
public:
    /// Binds the endpoint to the read-only source and to the build identity.
    HealthEndpoint(const IHealthSource& source, BuildInfo build);

    /// Answers a GET with the health card; any other method is not served.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    const IHealthSource& source_;
    BuildInfo build_;
};

}  // namespace boot
