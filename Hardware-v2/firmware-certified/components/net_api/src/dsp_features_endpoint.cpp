// uses-cert: stamp-file GOLD 5F65-23D1-0B28-908C
/// @file
/// The features routes: gate, body, the port, the state after.
#include "api/dsp_features_endpoint.hpp"

#include "api/dsp_answers.hpp"
#include "api/dsp_features_codec.hpp"
#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {
namespace {

/// What the state serves.
constexpr Route kShowRoute{boot::HttpMethod::Get,
                           commands::CommandId::DspRead};

/// What the change serves.
constexpr Route kChangeRoute{boot::HttpMethod::Put,
                             commands::CommandId::DspWrite};

/// 400 with the error body of the legacy firmware.
// uses-cert: stamp GOLD 19BA-8062-3136-1DA8
boot::HttpResponse badBody(std::string_view token)
{
    return {boot::HttpStatus::BadRequest, legacyErrorAnswer(token)};
}

}  // namespace

// uses-cert: stamp GOLD 7896-07A7-548B-7814
boot::HttpResponse DspFeaturesEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Put) {
        return write(request);
    }
    if (const auto refusal = refusalOf(request, kShowRoute, gate_)) {
        return *refusal;
    }
    return state();
}

// uses-cert: stamp GOLD C019-E4C2-EDBB-0D24
boot::HttpResponse DspFeaturesEndpoint::write(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kChangeRoute, gate_)) {
        return *refusal;
    }
    if (request.body.empty()) {
        return badBody(tokens::kEmptyBody);
    }
    const auto change = parseDspFeatureChange(request.body);
    if (!change) {
        return badBody(tokens::kInvalidFeatures);
    }
    const auto applied = port_.apply(*change);
    if (!applied) {
        return dspFailureResponse(applied.error());
    }
    return state();
}

// uses-cert: stamp GOLD C094-2C06-A04B-C5DC
boot::HttpResponse DspFeaturesEndpoint::state() const
{
    const auto view = port_.features();
    if (!view) {
        return dspFailureResponse(view.error());
    }
    return okResponse(serializeDspFeatures(*view));
}

}  // namespace api
