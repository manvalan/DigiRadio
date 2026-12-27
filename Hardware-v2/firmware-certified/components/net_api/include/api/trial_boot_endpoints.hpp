// uses-cert: stamp-file GOLD A56F-62F5-15B4-D6AB
/// @file
/// The routes of POWER_UP and of the DAB injection of the trial image.
/// Never composed in a release.
#pragma once

#include "api/trial_endpoints.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/trial/powerup reads the trial of POWER_UP; PUT with any of
/// {"ibias","ibias_run","ctun","tr_size","arg9"} puts them over the
/// pending ones, for the next analog power-on.
// uses-cert: stamp GOLD 44FF-7459-A03C-02A5
class TrialPowerUpEndpoint final : public boot::IEndpoint {
public:
    /// The ports must outlive the endpoint.
    explicit TrialPowerUpEndpoint(const TrialPorts& ports) noexcept;

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse adopt(const boot::HttpRequest& request);

    TrialPorts ports_;
};

/// GET /api/trial/dab-injection reads the injection of the DAB tunes; PUT
/// {"mode":"auto"|"low"|"high"} chooses it for the next tunes.
// uses-cert: stamp GOLD 4328-DC97-3DFA-47D7
class TrialInjectionEndpoint final : public boot::IEndpoint {
public:
    /// The ports must outlive the endpoint.
    explicit TrialInjectionEndpoint(const TrialPorts& ports) noexcept;

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse choose(const boot::HttpRequest& request);

    TrialPorts ports_;
};

}  // namespace api
