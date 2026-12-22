// uses-cert: stamp-file GOLD 8DB3-2D49-2530-129E
/// @file
/// The version route: gate, two port reads, answer.

#include "api/version_endpoint.hpp"

#include "api/endpoint_answers.hpp"
#include "api/route_features.hpp"
#include "api/version_codec.hpp"

namespace api {

// uses-cert: stamp GOLD 5287-EB3A-CDE0-6632
boot::HttpResponse VersionEndpoint::handle(const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Get, commands::CommandId::Status};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto answer = read();
    if (!answer) {
        return portFailureResponse(PortDomain::System, answer.error());
    }
    return okResponse(serializeVersion(*answer, featuresOf(kRouteGroups)));
}

// uses-cert: stamp GOLD CC6F-F08F-CBBF-36A8
std::expected<VersionAnswer, PortFailure> VersionEndpoint::read() const
{
    const auto image = ports_.image.current();
    if (!image) {
        return std::unexpected(image.error());
    }
    const auto address = ports_.station.address();
    if (!address) {
        return std::unexpected(address.error());
    }
    const auto safeAp = ports_.safeAp.name();
    if (!safeAp) {
        return std::unexpected(safeAp.error());
    }
    const auto trial = progressOf(*image);
    if (!trial) {
        return std::unexpected(trial.error());
    }
    return VersionAnswer{*image, *address, *safeAp, *trial,
                         ports_.site.outcome()};
}

std::expected<std::optional<TrialProgressView>, PortFailure>
// uses-cert: stamp GOLD 0A64-7B6A-E48F-E6D2
VersionEndpoint::progressOf(const RunningImageView& image) const
{
    if (image.trial == TrialState::Confirmed) {
        return std::nullopt;
    }
    const auto progress = ports_.trial.progress();
    if (!progress) {
        return std::unexpected(progress.error());
    }
    return *progress;
}

}  // namespace api
