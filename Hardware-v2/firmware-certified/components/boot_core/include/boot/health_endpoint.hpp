// uses-cert: stamp-file GOLD 791D-2B43-7519-3EBC
/// @file
/// Endpoint that reports the health card. A query only: it holds no boot
/// control, so reading the health can never confirm or reject an image.
#pragma once

#include "boot/app_identity.hpp"
#include "boot/endpoint.hpp"
#include "boot/health_source.hpp"
#include "boot/health_render.hpp"
#include "boot/http_types.hpp"

namespace boot {

/// Answers GET with the health card rendered from a read-only source.
// uses-cert: stamp GOLD EB3C-3F2E-9335-D386
class HealthEndpoint : public IEndpoint {
public:
    /// Binds the endpoint to the read-only source and to the build identity.
    HealthEndpoint(const IHealthSource& source, BuildInfo build);

    /// Also adds the members the app requires, read from the identity
    /// source; both sources must outlive the endpoint.
    HealthEndpoint(const IHealthSource& source, BuildInfo build,
                   const IAppIdentitySource& identity);

    /// Answers a GET with the health card; any other method is not served.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    /// The card of this instant.
    [[nodiscard]] std::string card() const;

    const IHealthSource& source_;
    BuildInfo build_;
    const IAppIdentitySource* identity_ = nullptr;
};

}  // namespace boot
