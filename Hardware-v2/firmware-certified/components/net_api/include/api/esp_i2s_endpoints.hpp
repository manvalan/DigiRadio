// uses-cert: stamp-file GOLD 4BB5-A6B4-7ADE-4DCE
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
// uses-cert: stamp GOLD F17F-425D-2920-8F73
struct EspI2sPorts {
    /// The command layer.
    const commands::CommandDispatcher& dispatcher;
    /// The option of the board.
    IEspI2sSetting& option;
    /// The command gate.
    const ICommandGate& gate;
};

/// GET: the value in use, the stored one and whether a restart is needed.
// uses-cert: stamp GOLD 6D0F-51D7-2938-5CF8
class EspI2sQueryEndpoint final : public boot::IEndpoint {
public:
    /// Reads the option, which, with the gate, must outlive the endpoint.
    // uses-cert: stamp GOLD 42CA-84CD-85BC-DB5F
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
// uses-cert: stamp GOLD E173-E97F-877A-166E
class EspI2sSwitchEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one value over the ports.
    // uses-cert: stamp GOLD 0599-44E8-F5AA-0875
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
