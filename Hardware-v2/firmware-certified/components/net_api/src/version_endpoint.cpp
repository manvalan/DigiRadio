// uses-cert: stamp-file GOLD D954-4070-60A4-AD02
/// @file
/// The version route: gate, two port reads, answer.

#include "api/version_endpoint.hpp"

#include "api/endpoint_answers.hpp"
#include "api/version_codec.hpp"

namespace api {

// uses-cert: stamp GOLD 51AA-E348-CFE9-385E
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
    return okResponse(serializeVersion(*answer, ports_.features.names()));
}

// uses-cert: stamp GOLD BCD8-E2A7-4985-3A65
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
                         ports_.update.site.outcome(),
                         ports_.update.safeNetwork.state()};
}

std::expected<std::optional<TrialProgressView>, PortFailure>
// uses-cert: stamp GOLD DD4E-831E-09C1-603E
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
