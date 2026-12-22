// uses-cert: stamp-file GOLD 474B-2167-2A17-ECD1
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
// uses-cert: stamp GOLD 92C9-BA91-DD58-A017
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

// uses-cert: stamp GOLD D29F-A068-9860-F100
ConsentEndpoint::ConsentEndpoint(IConfirmConsent& consent,
                                 ConfirmProgress& progress) noexcept
    : consent_(consent), progress_(progress)
{
}

// uses-cert: stamp GOLD 03D8-7EC1-41AC-1790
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
// uses-cert: stamp GOLD F02F-7A0C-AD18-ADA2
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
