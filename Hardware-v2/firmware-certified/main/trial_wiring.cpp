// uses-cert: stamp-file GOLD B9D8-8082-F129-3FF4
/// @file
/// The trial image of the Si4684: the writes kept in RAM and the
/// /api/trial/ routes, registered after the routes of the API. Compiled
/// only with DIGIRADIO_TRIAL_RADIO; never in a release.

#include <array>
#include <optional>

#include "api/trial_constants.hpp"
#include "api/trial_endpoints.hpp"
#include "boot_shell/endpoint_route.hpp"
#include "radio/trial_boot.hpp"
#include "radio/trial_injection.hpp"
#include "radio/trial_overrides.hpp"
#include "radio_api/trial_control_adapter.hpp"
#include "trial_wiring.hpp"
#include "wiring.hpp"

namespace firmware {

namespace {

/// The endpoints of the trial over its port.
// uses-cert: stamp GOLD 1ACC-B95F-FAB5-0F53
struct TrialEndpoints {
    /// GET and PUT /api/trial/property.
    api::TrialPropertyEndpoint property;
    /// GET /api/trial/test-rssi.
    api::TrialTestRssiEndpoint rssi;
    /// GET /api/trial/state.
    api::TrialStateEndpoint state;
    /// POST /api/trial/factory.
    api::TrialFactoryEndpoint factory;
    /// GET /api/trial/signal.
    api::TrialSignalEndpoint signal;
};

/// The port, its endpoints and their handlers.
// uses-cert: stamp GOLD 31AB-EFF4-B0C5-5D5F
struct TrialParts {
    /// Over the queue of the radio and the clock of the deadlines.
    TrialParts(radio_api::IRadioCommandQueue& queue,
               const core::IMonotonicClock& clock,
               const api::ICommandGate& gate);

    /// The port over the radio task.
    radio_api::TrialControlAdapter adapter;
    /// The endpoints.
    TrialEndpoints endpoints;
    /// One handler for each path and method.
    std::array<boot_shell::EndpointRoute, api::kTrialRouteSlotsUsed> routes;
};

// uses-cert: stamp GOLD CEF3-0D1F-9A80-7F1D
TrialParts::TrialParts(radio_api::IRadioCommandQueue& queue,
                       const core::IMonotonicClock& clock,
                       const api::ICommandGate& gate)
    : adapter(queue, clock),
      endpoints{api::TrialPropertyEndpoint({adapter, gate}),
                api::TrialTestRssiEndpoint({adapter, gate}),
                api::TrialStateEndpoint({adapter, gate}),
                api::TrialFactoryEndpoint({adapter, gate}),
                api::TrialSignalEndpoint({adapter, gate})},
      routes{{{endpoints.property, boot::HttpMethod::Get,
               api::kTrialPropertyPath},
              {endpoints.property, boot::HttpMethod::Put,
               api::kTrialPropertyPath},
              {endpoints.rssi, boot::HttpMethod::Get,
               api::kTrialTestRssiPath},
              {endpoints.state, boot::HttpMethod::Get, api::kTrialStatePath},
              {endpoints.factory, boot::HttpMethod::Post,
               api::kTrialFactoryPath},
              {endpoints.signal, boot::HttpMethod::Get,
               api::kTrialSignalPath}}}
{
}

/// The methods of the handlers, in their order.
constexpr std::array<boot::HttpMethod, api::kTrialRouteSlotsUsed> kMethods{
    boot::HttpMethod::Get, boot::HttpMethod::Put, boot::HttpMethod::Get,
    boot::HttpMethod::Get, boot::HttpMethod::Post, boot::HttpMethod::Get};

/// Starts the API, then adds the trial routes once the radio is built.
// uses-cert: stamp GOLD BAC3-3761-FC8D-AE21
class TrialListener final : public boot::IHttpListener {
public:
    /// The board must outlive the listener.
    // uses-cert: stamp GOLD 828C-2B7B-0A1A-068D
    explicit TrialListener(Board& board) noexcept : board_(board) {}

    /// The API first; ListenFailed when a trial route is refused.
    [[nodiscard]] std::expected<void, boot::BootError> start() override;

private:
    /// Registers the handlers the server does not have yet.
    [[nodiscard]] std::expected<void, boot::BootError> addRoutes(
        TrialParts& parts);

    Board& board_;
    std::optional<TrialParts> parts_;
    std::size_t registered_ = 0;
};

// uses-cert: stamp GOLD A105-3313-93D1-ADD1
std::expected<void, boot::BootError> TrialListener::start()
{
    auto& radio = board_.services.radio.stack;
    return board_.services.api.server.start().and_then([&] {
        if (!radio) {
            return std::expected<void, boot::BootError>{};
        }
        if (!parts_) {
            parts_.emplace(radio->readers().queue, board_.base.link.clock,
                           board_.services.api.gate);
        }
        return addRoutes(*parts_);
    });
}

// uses-cert: stamp GOLD BC34-CDEB-7195-A1B3
std::expected<void, boot::BootError> TrialListener::addRoutes(
    TrialParts& parts)
{
    for (; registered_ < parts.routes.size(); ++registered_) {
        boot_shell::EndpointRoute& route = parts.routes[registered_];
        if (!board_.seams.radio.http.registerRoute(
                route.path(), kMethods[registered_], route)) {
            return std::unexpected(boot::BootError::ListenFailed);
        }
    }
    return {};
}

/// Frees the parts of the trial.
// uses-cert: stamp GOLD 863A-42CF-10D1-C5C2
void dropTrial(TrialSide* side)
{
    std::default_delete<TrialSide>{}(side);
}

}  // namespace

/// The writes, the POWER_UP and the injection in RAM, which a restart
/// forgets, and the listener of the API.
// uses-cert: stamp GOLD 2D18-5850-4491-3FED
struct TrialSide {
    /// The writes of the trial.
    radio::TrialOverrides writes;
    /// POWER_UP of the next boot, with one fallback to the factory.
    radio::TrialBoot boot;
    /// The injection of the DAB tunes.
    radio::TrialInjection injection;
    /// The API and the trial routes, once the board asks for them.
    std::optional<TrialListener> listener;
};

// uses-cert: stamp GOLD 17CE-7163-D560-7DCD
TrialSlot makeTrialSlot()
{
    return TrialSlot(std::make_unique<TrialSide>().release(), &dropTrial);
}

// uses-cert: stamp GOLD 2A37-F8EB-05AF-C090
radio_shell::RadioTrialPorts trialPorts(const TrialSlot& slot)
{
    return {&slot->writes, &slot->boot, &slot->injection};
}

// uses-cert: stamp GOLD C501-65EA-69F4-BDC0
boot::IHttpListener& appListener(Board& board)
{
    TrialSide& side = *board.services.radio.trial;
    if (!side.listener) {
        side.listener.emplace(board);
    }
    return *side.listener;
}

}  // namespace firmware
