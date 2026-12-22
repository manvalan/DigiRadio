// uses-cert: stamp-file GOLD 97FB-F909-6367-74C2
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
// uses-cert: stamp GOLD 7FE0-D20F-9A65-69A8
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

// uses-cert: stamp GOLD B751-63E5-2F6D-1114
boot::HttpResponse bluetoothFailureResponse(PortFailure failure)
{
    const std::string_view token = moduleToken(failure);
    if (token.empty()) {
        return portFailureResponse(PortDomain::Audio, failure);
    }
    return {boot::HttpStatus::InternalError, errorAnswer(token)};
}

// uses-cert: stamp GOLD 48C8-5507-FFA6-5BB4
boot::HttpResponse bluetoothBodyResponse(ApiError error)
{
    const std::string_view reason = error == ApiError::MissingField
                                        ? tokens::kMissingField
                                        : tokens::kInvalidJson;
    return {boot::HttpStatus::BadRequest, errorAnswer(reason)};
}

// uses-cert: stamp GOLD 2FE1-F321-2EC1-1435
boot::HttpResponse bluetoothChangeResponse(
    const std::expected<void, PortFailure>& done, std::string_view status)
{
    if (!done) {
        return bluetoothFailureResponse(done.error());
    }
    return okResponse(statusAnswer(status));
}

}  // namespace api
