// uses-cert: stamp-file GOLD BDB6-47C5-CF2F-EDDB
/// @file
/// The answer of a Bluetooth operation that failed.
#include "api/bluetooth_answers.hpp"

#include <string_view>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// The legacy token of a fault of the module; empty for the others. A
/// module not booted is a refusal for its state: the common rows answer it
/// 409 with the same token.
// uses-cert: stamp GOLD F976-6531-2692-4C42
std::string_view moduleToken(PortFailure failure)
{
    if (failure == PortFailure::Timeout) {
        return tokens::kAtTimeout;
    }
    if (failure == PortFailure::Rejected) {
        return tokens::kAtError;
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD B2C9-5310-896F-665C
boot::HttpResponse bluetoothFailureResponse(PortFailure failure)
{
    const std::string_view token = moduleToken(failure);
    if (token.empty()) {
        return portFailureResponse(PortDomain::Audio, failure);
    }
    return {boot::HttpStatus::InternalError, errorAnswer(token)};
}

// uses-cert: stamp GOLD EC79-4D14-4EB0-1168
boot::HttpResponse bluetoothBodyResponse(ApiError error)
{
    const std::string_view reason = error == ApiError::MissingField
                                        ? tokens::kMissingField
                                        : tokens::kInvalidJson;
    return {boot::HttpStatus::BadRequest, errorAnswer(reason)};
}

// uses-cert: stamp GOLD AEBA-4C11-F78C-3DBA
boot::HttpResponse bluetoothChangeResponse(
    const std::expected<void, PortFailure>& done, std::string_view status)
{
    if (!done) {
        return bluetoothFailureResponse(done.error());
    }
    return okResponse(statusAnswer(status));
}

}  // namespace api
