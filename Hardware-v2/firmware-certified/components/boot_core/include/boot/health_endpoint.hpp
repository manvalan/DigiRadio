// uses-cert: stamp-file GOLD 8FA8-551A-9BC9-9A8D
/// @file
/// Endpoint that reports the health card. A query only: it holds no boot
/// control, so reading the health can never confirm or reject an image.
#pragma once

#include "boot/app_identity.hpp"
#include "boot/endpoint.hpp"
#include "boot/health_source.hpp"
#include "boot/health_render.hpp"
#include "boot/health_sections.hpp"
#include "boot/http_types.hpp"

namespace boot {

/// Answers GET with the health card rendered from a read-only source.
// uses-cert: stamp GOLD 3A38-B4FC-5236-6EFC
class HealthEndpoint : public IEndpoint {
public:
    /// Binds the endpoint to the read-only source and to the build identity.
    HealthEndpoint(const IHealthSource& source, BuildInfo build);

    /// Also adds the members the app requires, read from the identity
    /// source; both sources must outlive the endpoint.
    HealthEndpoint(const IHealthSource& source, BuildInfo build,
                   const IAppIdentitySource& identity);

    /// Adds the sections of the chapters after the card; the sections must
    /// outlive the endpoint.
    HealthEndpoint(const IHealthSource& source, BuildInfo build,
                   HealthSections sections);

    /// The members of the app and then the sections; the sources and the
    /// sections must outlive the endpoint.
    HealthEndpoint(const IHealthSource& source, BuildInfo build,
                   const IAppIdentitySource& identity,
                   HealthSections sections);

    /// Answers a GET with the health card; any other method is not served.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    /// The card of this instant.
    [[nodiscard]] std::string card() const;

    const IHealthSource& source_;
    BuildInfo build_;
    const IAppIdentitySource* identity_ = nullptr;
    HealthSections sections_;
};

}  // namespace boot
