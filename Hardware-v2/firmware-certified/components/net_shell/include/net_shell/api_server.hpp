// uses-cert: stamp-file GOLD D9B0-044F-B3A6-0E3F
/// @file
/// Registers the application API on the HTTP server of the boot path.
///
/// Composition, in the composition root: build the ports, the command gate
/// (api::HttpCommandGate) and the eighteen endpoints of net_api, pass them
/// in an ApiEndpoints to an ApiServer over the same IEspHttpApi as the boot
/// HttpServer, and call start() only after the boot HttpServer has started:
/// this class never starts the server, it only adds routes to it. Everything
/// given to it, and the ApiServer itself, must live as long as the server.
#pragma once

#include <array>
#include <expected>

#include "api/route_table.hpp"
#include "boot/boot_error.hpp"
#include "boot/endpoint.hpp"
#include "boot_shell/endpoint_route.hpp"
#include "boot_shell/esp_http_api.hpp"
#include "boot_shell/shell_constants.hpp"

namespace net_shell {

static_assert(api::kApiRouteCount <= boot_shell::kApplicationRouteSlots,
              "the HTTP server has no room for the API route table");

/// The endpoints of the tuner.
// uses-cert: stamp GOLD 9E1C-BB46-1EF9-7BE3
struct TunerApiEndpoints {
    /// GET the state.
    boot::IEndpoint& status;
    /// GET the DAB programmes.
    boot::IEndpoint& services;
    /// POST a tune.
    boot::IEndpoint& tune;
    /// POST a play.
    boot::IEndpoint& play;
    /// POST a seek.
    boot::IEndpoint& seek;
    /// GET and POST of service following.
    boot::IEndpoint& follow;
};

/// The endpoints of the analog domain, all POST.
// uses-cert: stamp GOLD 408E-727F-4D73-267C
struct AnalogApiEndpoints {
    /// Power on.
    boot::IEndpoint& on;
    /// Power off.
    boot::IEndpoint& off;
    /// Power on by itself after boot.
    boot::IEndpoint& autoOn;
    /// Power on only on a command.
    boot::IEndpoint& autoOff;
};

/// The endpoints of the saved stations.
// uses-cert: stamp GOLD E722-C49A-9E46-565C
struct StationApiEndpoints {
    /// GET the list and POST a station.
    boot::IEndpoint& list;
    /// POST a removal.
    boot::IEndpoint& remove;
    /// POST a move.
    boot::IEndpoint& reorder;
    /// POST the reset of an unreadable list.
    boot::IEndpoint& reset;
    /// POST the recall of a station.
    boot::IEndpoint& tune;
};

/// The endpoints of the application API, grouped by topic.
// uses-cert: stamp GOLD 153F-62BC-9126-F495
struct ApiEndpoints {
    /// The tuner.
    TunerApiEndpoints tuner;
    /// GET and PUT of the audio profile.
    boot::IEndpoint& audioProfile;
    /// The saved stations.
    StationApiEndpoints stations;
    /// GET the diagnostics.
    boot::IEndpoint& diag;
    /// The analog domain.
    AnalogApiEndpoints analog;
    /// GET the EEPROM report and POST a read of it.
    boot::IEndpoint& dspEeprom;
};

/// Serves every row of api::kApiRouteTable with its endpoint.
// uses-cert: stamp GOLD 1890-CE7D-4C2A-E60D
class ApiServer {
public:
    /// Uses the seam and the endpoints, which must outlive the server.
    ApiServer(boot_shell::IEspHttpApi& http,
              const ApiEndpoints& endpoints);

    /// Registers the routes on the listening server. Stops at the first
    /// refusal and answers ListenFailed.
    [[nodiscard]] std::expected<void, boot::BootError> start();

    /// True once at least one request of the API has been answered.
    [[nodiscard]] bool isServing() const noexcept;

private:
    boot_shell::IEspHttpApi& http_;
    std::array<boot_shell::EndpointRoute, api::kApiRouteCount> routes_;
};

}  // namespace net_shell
