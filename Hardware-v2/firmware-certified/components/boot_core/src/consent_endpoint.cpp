// uses-cert: stamp-file GOLD D29F-679C-A395-BC0A
/// @file
/// Consent endpoint: POST records the consent, nothing else changes.

#include "boot/consent_endpoint.hpp"

#include <optional>
#include <string_view>

#include "boot/endpoint_response.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

namespace {

/// The consent a body asks for: no body gives it, as a plain POST always
/// has. A body that names neither value asks for nothing.
// uses-cert: stamp GOLD C8C6-6145-5BBB-B06F
std::optional<ConfirmConsent> askedBy(std::string_view body) noexcept
{
    if (body.empty() || body == kJsonConsentGranted) {
        return ConfirmConsent::Granted;
    }
    if (body == kJsonConsentWithheld) {
        return ConfirmConsent::Withheld;
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 8689-D711-27F6-A4B7
ConsentEndpoint::ConsentEndpoint(IConfirmConsent& consent,
                                 ConfirmProgress& progress) noexcept
    : consent_(consent), progress_(progress)
{
}

// uses-cert: stamp GOLD C27B-8ED5-72CC-0480
HttpResponse ConsentEndpoint::handle(const HttpRequest& request)
{
    if (request.method != HttpMethod::Post) {
        return notServedResponse();
    }
    const std::optional<ConfirmConsent> asked = askedBy(request.body);
    if (!asked) {
        return failureResponse(EndpointFailure::ConsentBodyUnknown);
    }
    const auto held = progress_.hold();
    return apply(*asked);
}

/// A confirmed image takes no change; giving the consent also needs the hour
/// and the checks, taking it back needs nothing.
// uses-cert: stamp GOLD 891B-FDB7-A644-E008
HttpResponse ConsentEndpoint::apply(ConfirmConsent asked)
{
    const ConfirmStage stage = progress_.stage();
    if (stage == ConfirmStage::Confirmed) {
        return failureResponse(EndpointFailure::AlreadyConfirmed);
    }
    const bool gives = asked == ConfirmConsent::Granted;
    if (gives && stage != ConfirmStage::Ready) {
        return failureResponse(EndpointFailure::ConsentNotReady);
    }
    const auto stored = gives ? consent_.grant() : consent_.withdraw();
    if (!stored) {
        return failureResponse(EndpointFailure::ConsentNotStored);
    }
    JsonObjectBuilder json;
    json.addText(kJsonConfirmConsentField, consentName(consent_.consent()));
    return HttpResponse{HttpStatus::Ok, json.str()};
}

}  // namespace boot
