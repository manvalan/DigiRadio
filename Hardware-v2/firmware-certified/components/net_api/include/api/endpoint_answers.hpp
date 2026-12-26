// uses-cert: stamp-file GOLD A6B6-7430-3DA2-0FC7
/// @file
/// The HTTP answers the application endpoints share.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "api/json_builder.hpp"
#include "api/api_error.hpp"
#include "api/command_gate.hpp"
#include "api/port_failure.hpp"
#include "boot/http_types.hpp"

namespace api {

/// Family of the port that failed; a time-out has its own status in each.
/// TunerStatus is the status query, which answers apart from the commands.
/// System (Wi-Fi, standby and timers) answers as audio does. Alarms and
/// Spectrum take the statuses of audio and the {"error":token} body of the
/// legacy firmware.
enum class PortDomain {
    Tuner,
    Audio,
    Diagnostics,
    TunerStatus,
    System,
    Alarms,
    Spectrum
};

/// How the legacy firmware names the refusal of a request body.
enum class BodyRule {
    /// Tune and play: every refusal is invalid_json.
    AlwaysInvalidJson,
    /// Seek and audio: unreadable text is invalid_json; a member that is
    /// absent, of another type or out of range is missing_field.
    ByMember,
    /// Stations: every refusal is missing_field, InvalidName apart.
    AlwaysMissingField
};

/// The one method a path serves and the command it stands for.
// uses-cert: stamp GOLD 85BB-7AE7-D134-C8C3
struct Route {
    /// Method that is served.
    boot::HttpMethod method;
    /// Command asked to the gate.
    commands::CommandId command;
};

/// The answer that stops a request before its body and its port: the boot
/// not-served answer to another method, 403 to a refused command. Nothing
/// when the request may go on.
[[nodiscard]] std::optional<boot::HttpResponse> refusalOf(
    const boot::HttpRequest &request, const Route &route,
    const ICommandGate &gate);

/// The reason token of a refused body. InvalidName is invalid_name under
/// every rule.
[[nodiscard]] std::string_view requestErrorToken(BodyRule rule,
                                                 ApiError error);

/// 400 with the reason of a refused body.
[[nodiscard]] boot::HttpResponse requestErrorResponse(BodyRule rule,
                                                      ApiError error);

/// Status and reason of a failed port call, from one table (Diagnostics
/// answers as audio does):
///
///     failure      tuner  audio  tuner status  reason
///     Unavailable  503    503    503           unavailable
///     AnalogOff    503    503    503           analog_off
///     NotBooted    409    409    500           not_booted
///     Timeout      409    500    500           timeout
///     Rejected     409    409    500           rejected
///     NotFound     404    404    500           not_found
///     StoreFailed  500    500    500           store_failed
///     Busy         409    409    409           busy
///     NotAvailable 503    503    503           not_available
///     TuneFailed   409    409    500           tune_failed
///     Warming      503    503    503           warming
///     Held...      409    409    409           see below
///
/// The reason a held sound is told with; nothing for any other failure.
[[nodiscard]] std::optional<std::string_view> heldReasonOf(
    PortFailure failure);

/// 409 sound_held for a held failure, with the mixer as it then is in
/// "mixer": part of the request may have been made.
[[nodiscard]] boot::HttpResponse heldMixerResponse(
    PortFailure held, const JsonBuilder& mixer);

/// A held sound answers {"error":"sound_held","reason":...} with stopping,
/// sleep_fade, dsp_download, ota, restart_pending or standby.
/// The tuner status column follows the legacy GET, which answers 500 with
/// the reason to every failure of a tuner that is there. Busy is new and
/// answers 409 in every family.
/// Unlike the legacy firmware, a 503 carries an error body, not an empty one.
[[nodiscard]] boot::HttpResponse portFailureResponse(PortDomain domain,
                                                     PortFailure failure);

/// 403: the command registry refuses the command.
[[nodiscard]] boot::HttpResponse forbiddenResponse();

/// 200 with a JSON body.
[[nodiscard]] boot::HttpResponse okResponse(std::string body);

}  // namespace api
