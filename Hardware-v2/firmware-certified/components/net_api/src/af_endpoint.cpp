// uses-cert: stamp-file GOLD BDA4-FF70-6137-E64B
/// @file
/// Service following: gate, body, one change of the port, answer.

#include "api/af_endpoint.hpp"

#include "api/af_codec.hpp"
#include "api/endpoint_answers.hpp"

namespace api {

namespace {

/// What the query serves.
constexpr Route kReadRoute{boot::HttpMethod::Get,
    commands::CommandId::RadioRead};

/// What the change serves.
constexpr Route kWriteRoute{boot::HttpMethod::Post,
    commands::CommandId::RadioControl};

/// The answer to a body that cannot be taken.
// uses-cert: stamp GOLD 70F9-9A43-E778-379E
boot::HttpResponse refused(ApiError error)
{
    const BodyRule rule = error == ApiError::MissingField
                              ? BodyRule::AlwaysMissingField
                              : BodyRule::AlwaysInvalidJson;
    return requestErrorResponse(rule, error);
}

}  // namespace

// uses-cert: stamp GOLD 7116-E009-4D3C-9BF9
boot::HttpResponse AfFollowEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return write(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD F7F7-8554-7F33-C45B
boot::HttpResponse AfFollowEndpoint::read(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    return answer();
}

// uses-cert: stamp GOLD 2F71-ED59-4570-B3EE
boot::HttpResponse AfFollowEndpoint::write(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, gate_)) {
        return *refusal;
    }
    const auto change = parseAfChange(request.body);
    if (!change) {
        return refused(change.error());
    }
    const auto applied = follow_.apply(*change);
    if (!applied) {
        return portFailureResponse(PortDomain::Tuner, applied.error());
    }
    return answer();
}

// uses-cert: stamp GOLD EF59-BEBB-7488-62A4
boot::HttpResponse AfFollowEndpoint::answer() const
{
    const auto view = follow_.view();
    if (!view) {
        return portFailureResponse(PortDomain::Tuner, view.error());
    }
    return okResponse(serializeAfFollow(*view));
}

}  // namespace api
