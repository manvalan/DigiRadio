// uses-cert: stamp-file GOLD BF7D-F3E5-40A2-5823
/// @file
/// The answer of a Bluetooth operation that failed.
#include "api/bluetooth_answers.hpp"

#include <string_view>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// The legacy token of a failure of the module; empty for the others.
// uses-cert: stamp GOLD 0936-1FFF-E554-91F7
std::string_view moduleToken(PortFailure failure)
{
    if (failure == PortFailure::NotBooted) {
        return tokens::kNotBooted;
    }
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
