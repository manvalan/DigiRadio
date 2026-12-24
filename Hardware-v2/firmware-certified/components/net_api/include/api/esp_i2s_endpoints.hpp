// uses-cert: stamp-file GOLD 73B8-CFE6-4DF1-E7AB
/// @file
/// GET /api/board/esp-i2s and POST on and off. A change is stored and takes
/// effect at the next restart.
#pragma once

#include "api/command_gate.hpp"
#include "api/esp_i2s_setting.hpp"
#include "boot/endpoint.hpp"
#include "commands/command_dispatcher.hpp"

namespace api {

/// What the writes use; everything outlives the endpoints.
// uses-cert: stamp GOLD 958E-D437-B89E-E6E6
struct EspI2sPorts {
    /// The command layer.
    const commands::CommandDispatcher& dispatcher;
    /// The option of the board.
    IEspI2sSetting& option;
    /// The command gate.
    const ICommandGate& gate;
};

/// GET: the value in use, the stored one and whether a restart is needed.
// uses-cert: stamp GOLD ABC6-D7F8-0BD3-8AEE
class EspI2sQueryEndpoint final : public boot::IEndpoint {
public:
    /// Reads the option, which, with the gate, must outlive the endpoint.
    // uses-cert: stamp GOLD F3AD-DA18-B97B-0EE9
    EspI2sQueryEndpoint(const IEspI2sSetting& option,
                        const ICommandGate& gate) noexcept
        : option_(option), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const IEspI2sSetting& option_;
    const ICommandGate& gate_;
};

/// POST on or off. On needs {"confirm":"esp-i2s-on"}, else 409
/// not_confirmed; off reads no body.
// uses-cert: stamp GOLD C25F-F1BE-B851-9BB8
class EspI2sSwitchEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one value over the ports.
    // uses-cert: stamp GOLD D723-808A-A34A-63BA
    EspI2sSwitchEndpoint(const EspI2sPorts& ports,
                         dsp::Esp32I2s wanted) noexcept
        : ports_(ports), wanted_(wanted)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse store(
        const platform::ExplicitCommand& command);

    EspI2sPorts ports_;
    dsp::Esp32I2s wanted_;
};

}  // namespace api
