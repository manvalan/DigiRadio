// uses-cert: stamp-file GOLD 2C9B-85DF-2A8A-37FC
/// @file
/// Consent endpoint: POST records the consent, nothing else changes.

#include "boot/consent_endpoint.hpp"

#include "boot/endpoint_response.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD D3AC-4807-5618-D03E
ConsentEndpoint::ConsentEndpoint(IConfirmConsent& consent) noexcept
    : consent_(consent)
{
}

// uses-cert: stamp GOLD F5BF-D259-71A6-52A6
HttpResponse ConsentEndpoint::handle(const HttpRequest& request)
{
    if (request.method != HttpMethod::Post) {
        return notServedResponse();
    }
    if (!consent_.grant()) {
        return failureResponse(EndpointFailure::ConsentNotStored);
    }
    JsonObjectBuilder json;
    json.addText(kJsonConfirmConsentField, consentName(consent_.consent()));
    return HttpResponse{HttpStatus::Ok, json.str()};
}

}  // namespace boot
