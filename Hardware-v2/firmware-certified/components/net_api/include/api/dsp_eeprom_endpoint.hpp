// uses-cert: stamp-file GOLD 668A-5549-17C3-F3DD
/// @file
/// The endpoint of the self boot EEPROM of the DSP.
#pragma once

#include <optional>

#include "api/command_gate.hpp"
#include "api/u14_control.hpp"
#include "boot/endpoint.hpp"
#include "commands/command_dispatcher.hpp"

namespace api {

/// GET answers what is known and changes nothing; POST asks for one read,
/// with the token the dispatcher gives for that command over HTTP.
// uses-cert: stamp GOLD 07E7-29E6-90EE-699A
class DspEepromEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port, the gate and the dispatcher, which must outlive the
    /// endpoint.
    // uses-cert: stamp GOLD CFDF-61A1-FA9F-FAC7
    DspEepromEndpoint(IU14Control& eeprom, const ICommandGate& gate,
        const commands::CommandDispatcher& dispatcher) noexcept
        : eeprom_(eeprom), gate_(gate), dispatcher_(dispatcher) {}

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

    /// Asks for one read with this token, once the gate has let the request
    /// through; without the token of a person's command it is forbidden and
    /// nothing is asked of the port.
    [[nodiscard]] boot::HttpResponse start(
        const std::optional<platform::ExplicitCommand>& token);

private:
    [[nodiscard]] boot::HttpResponse report(
        const boot::HttpRequest& request) const;
    [[nodiscard]] boot::HttpResponse read(const boot::HttpRequest& request);

    IU14Control& eeprom_;
    const ICommandGate& gate_;
    const commands::CommandDispatcher& dispatcher_;
};

}  // namespace api
