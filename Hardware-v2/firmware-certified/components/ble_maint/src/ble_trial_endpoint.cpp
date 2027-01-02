// uses-cert: stamp-file GOLD 6FAD-91CC-381C-574D
/// @file
/// Route of the trial BLE switch: read it, set it, never show a secret.

#include "ble_maint/ble_trial_endpoint.hpp"

#include <array>
#include <string>
#include <utility>

#include "ble_maint/ble_trial_constants.hpp"
#include "ble_maint/error_response.hpp"
#include "ble_maint/flat_json.hpp"
#include "boot/endpoint_response.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace ble_maint {

namespace {

/// Names of the states of the BLE, in the order of BleStatus, as the health
/// card gives them.
constexpr auto kBleNames = std::to_array<std::string_view>({
    boot::kJsonBleNotStarted,
    boot::kJsonBleNoPassword,
    boot::kJsonBleRecordCorrupt,
    boot::kJsonBleStoreUnreadable,
    boot::kJsonBleTransportFailed,
    boot::kJsonBleRunning,
    boot::kJsonBleLocked,
    boot::kJsonBleStopped,
    boot::kJsonBleNoEventLoop,
});

static_assert(kBleNames.size() ==
                  std::to_underlying(boot::BleStatus::NoEventLoop) + 1,
              "one name for each state of the BLE");

/// The mode the body names, or an error for any other body.
// uses-cert: stamp GOLD 5079-F132-DC91-EF50
std::expected<BleTrialMode, TrialModeError> modeOf(std::string_view body)
{
    const auto fields = parseFlatObject(body);
    if (!fields) {
        return std::unexpected(TrialModeError::Unknown);
    }
    const std::string* value = findValue(*fields, kBleTrialModeField);
    if (value == nullptr) {
        return std::unexpected(TrialModeError::Unknown);
    }
    return parseBleTrialMode(*value);
}

}  // namespace

// uses-cert: stamp GOLD 27CE-B4A6-0414-C96C
BleTrialEndpoint::BleTrialEndpoint(const TrialEndpointParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 2D86-1587-9432-B119
boot::HttpResponse BleTrialEndpoint::handle(const boot::HttpRequest& request)
{
    switch (request.method) {
    case boot::HttpMethod::Get:
        return state();
    case boot::HttpMethod::Put:
        return change(request.body);
    default:
        break;
    }
    return boot::notServedResponse();
}

// uses-cert: stamp GOLD 6DF0-A394-2D02-3C08
boot::HttpResponse BleTrialEndpoint::change(std::string_view body)
{
    const auto mode = modeOf(body);
    if (!mode) {
        return errorResponse(boot::HttpStatus::BadRequest, kBleTrialBadMode);
    }
    if (!prepareFor(*mode)) {
        return errorResponse(boot::HttpStatus::InternalError,
                             kBleTrialRecordFailed);
    }
    parts_.trial.set(*mode, parts_.clock.now());
    return state();
}

/// Only On needs something first: the random record, built once.
// uses-cert: stamp GOLD 7DF9-4A19-B240-18E1
bool BleTrialEndpoint::prepareFor(BleTrialMode mode)
{
    return mode != BleTrialMode::On || parts_.ephemeral.prepare().has_value();
}

/// Only names: the mode, whether a password is stored, the BLE state.
// uses-cert: stamp GOLD DCF6-F3A7-6D74-8B85
boot::HttpResponse BleTrialEndpoint::state() const
{
    boot::JsonObjectBuilder json;
    json.addText(kBleTrialModeField,
                 bleTrialModeName(parts_.trial.mode(parts_.clock.now())));
    json.addText(kBleTrialPasswordField, passwordName());
    json.addText(boot::kJsonBleField,
                 kBleNames[std::to_underlying(parts_.status.get())]);
    return boot::HttpResponse{boot::HttpStatus::Ok, json.str()};
}

/// An unreadable store counts as absent: it gives no usable password.
// uses-cert: stamp GOLD 3B3F-3585-D140-7BCD
std::string_view BleTrialEndpoint::passwordName() const
{
    const auto loaded = parts_.real.load();
    const bool present = loaded && loaded->has_value();
    return present ? kBleTrialPasswordPresent : kBleTrialPasswordAbsent;
}

}  // namespace ble_maint
