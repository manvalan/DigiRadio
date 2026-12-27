// uses-cert: stamp-file GOLD 3C47-5F85-E3CB-332C
/// @file
/// The trial image of the Si4684: the writes kept in RAM and the
/// /api/trial/ routes, registered after the routes of the API. Compiled
/// only with DIGIRADIO_TRIAL_RADIO; never in a release.

#include <array>
#include <optional>

#include "api/trial_boot_endpoints.hpp"
#include "api/trial_constants.hpp"
#include "api/trial_endpoints.hpp"
#include "boot_shell/endpoint_route.hpp"
#include "boot_shell/shell_constants.hpp"
#include "radio/trial_boot.hpp"
#include "radio/trial_injection.hpp"
#include "radio/trial_overrides.hpp"
#include "radio_api/trial_boot_adapter.hpp"
#include "radio_api/trial_control_adapter.hpp"
#include "trial_wiring.hpp"
#include "wiring.hpp"

namespace firmware {

namespace {

static_assert(api::kTrialRouteSlotsUsed == boot_shell::kTrialRouteSlots,
              "the server must hold a handler for each trial route");

/// The endpoints of the trial over its port.
// uses-cert: stamp GOLD 610C-1B9C-7473-096F
struct TrialEndpoints {
    /// Every endpoint over the same ports.
    // uses-cert: stamp GOLD 4277-02AB-C0D6-443B
    explicit TrialEndpoints(const api::TrialPorts& ports)
        : property(ports), rssi(ports), state(ports), factory(ports),
          signal(ports), powerUp(ports), injection(ports)
    {
    }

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
    /// GET and PUT /api/trial/powerup.
    api::TrialPowerUpEndpoint powerUp;
    /// GET and PUT /api/trial/dab-injection.
    api::TrialInjectionEndpoint injection;
};

/// What the parts of the trial are built over.
// uses-cert: stamp GOLD 2C41-CA63-F084-E00A
struct TrialSources {
    /// The queue of the radio task.
    radio_api::IRadioCommandQueue& queue;
    /// The clock of the deadlines.
    const core::IMonotonicClock& clock;
    /// The command gate of the HTTP channel.
    const api::ICommandGate& gate;
    /// The trial objects of the radio.
    radio_api::TrialBootParts boot;
};

/// One handler for each path and method, in the order of kMethods.
// uses-cert: stamp GOLD 779F-BD53-1B9A-F12C
std::array<boot_shell::EndpointRoute, api::kTrialRouteSlotsUsed> routesOf(
    TrialEndpoints& endpoints)
{
    using boot::HttpMethod;
    return {{
        {endpoints.property, HttpMethod::Get, api::kTrialPropertyPath},
        {endpoints.property, HttpMethod::Put, api::kTrialPropertyPath},
        {endpoints.rssi, HttpMethod::Get, api::kTrialTestRssiPath},
        {endpoints.state, HttpMethod::Get, api::kTrialStatePath},
        {endpoints.factory, HttpMethod::Post, api::kTrialFactoryPath},
        {endpoints.signal, HttpMethod::Get, api::kTrialSignalPath},
        {endpoints.powerUp, HttpMethod::Get, api::kTrialPowerUpPath},
        {endpoints.powerUp, HttpMethod::Put, api::kTrialPowerUpPath},
        {endpoints.injection, HttpMethod::Get, api::kTrialInjectionPath},
        {endpoints.injection, HttpMethod::Put, api::kTrialInjectionPath},
    }};
}

/// The ports, their endpoints and their handlers.
// uses-cert: stamp GOLD F645-AD67-0060-9E01
struct TrialParts {
    /// Over the radio, its clock, the gate and the trial objects.
    explicit TrialParts(const TrialSources& sources);

    /// The port over the radio task.
    radio_api::TrialControlAdapter adapter;
    /// The port of POWER_UP and of the injection.
    radio_api::TrialBootAdapter boot;
    /// The endpoints.
    TrialEndpoints endpoints;
    /// One handler for each path and method.
    std::array<boot_shell::EndpointRoute, api::kTrialRouteSlotsUsed> routes;
};

// uses-cert: stamp GOLD 10E9-CCCA-47C2-ECA2
TrialParts::TrialParts(const TrialSources& sources)
    : adapter(sources.queue, sources.clock),
      boot(sources.boot),
      endpoints({adapter, boot, sources.gate}),
      routes(routesOf(endpoints))
{
}

/// The methods of the handlers, in their order.
constexpr std::array<boot::HttpMethod, api::kTrialRouteSlotsUsed> kMethods{
    boot::HttpMethod::Get, boot::HttpMethod::Put, boot::HttpMethod::Get,
    boot::HttpMethod::Get, boot::HttpMethod::Post, boot::HttpMethod::Get,
    boot::HttpMethod::Get, boot::HttpMethod::Put, boot::HttpMethod::Get,
    boot::HttpMethod::Put};

/// Starts the API, then adds the trial routes once the radio is built.
// uses-cert: stamp GOLD 5255-C134-2298-5B45
class TrialListener final : public boot::IHttpListener {
public:
    /// The board and the trial objects must outlive the listener.
    // uses-cert: stamp GOLD D73A-C120-9789-5ADD
    TrialListener(Board& board, radio::TrialBoot& boot,
                  radio::TrialInjection& injection) noexcept
        : board_(board), boot_(boot), injection_(injection)
    {
    }

    /// The API first; ListenFailed when a trial route is refused.
    [[nodiscard]] std::expected<void, boot::BootError> start() override;

private:
    /// Registers the handlers the server does not have yet.
    [[nodiscard]] std::expected<void, boot::BootError> addRoutes(
        TrialParts& parts);

    /// Builds the parts once the radio and its trial of POWER_UP are.
    [[nodiscard]] TrialParts* parts();

    Board& board_;
    radio::TrialBoot& boot_;
    radio::TrialInjection& injection_;
    std::optional<TrialParts> parts_;
    std::size_t registered_ = 0;
};

// uses-cert: stamp GOLD EA52-ECCE-4B4D-3C65
std::expected<void, boot::BootError> TrialListener::start()
{
    return board_.services.api.server.start().and_then([this] {
        TrialParts* const built = parts();
        if (built == nullptr) {
            return std::expected<void, boot::BootError>{};
        }
        return addRoutes(*built);
    });
}

// uses-cert: stamp GOLD 6249-E8B5-9B66-4A12
TrialParts* TrialListener::parts()
{
    auto& radio = board_.services.radio.stack;
    radio::TrialPowerUp* const trial = boot_.trial();
    if (!parts_ && radio && trial != nullptr) {
        parts_.emplace(TrialSources{
            radio->readers().queue, board_.base.link.clock,
            board_.services.api.gate, {*trial, injection_}});
    }
    return parts_ ? &*parts_ : nullptr;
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

// uses-cert: stamp GOLD 6FE2-64EB-BE8A-B882
boot::IHttpListener& appListener(Board& board)
{
    TrialSide& side = *board.services.radio.trial;
    if (!side.listener) {
        side.listener.emplace(board, side.boot, side.injection);
    }
    return *side.listener;
}

}  // namespace firmware
