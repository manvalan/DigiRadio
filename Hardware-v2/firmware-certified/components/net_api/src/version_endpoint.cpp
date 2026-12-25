// uses-cert: stamp-file GOLD 2C44-4E02-3E96-909F
/// @file
/// The version route: gate, two port reads, answer.

#include "api/version_endpoint.hpp"

#include "api/endpoint_answers.hpp"
#include "api/version_codec.hpp"

namespace api {

// uses-cert: stamp GOLD 07AF-CA53-169A-E4AE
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

// uses-cert: stamp GOLD 8F3C-72AA-B36C-DBDE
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
                         ports_.update.safeNetwork.state(),
                         page_.pageSource()};
}

std::expected<std::optional<TrialProgressView>, PortFailure>
// uses-cert: stamp GOLD A5F2-AE68-1382-B25D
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
