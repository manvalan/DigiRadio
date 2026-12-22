// uses-cert: stamp-file GOLD 8E89-A1C3-1560-5F4A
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

}  // namespace api
