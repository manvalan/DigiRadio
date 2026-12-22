// uses-cert: stamp-file GOLD F072-FF6A-F1C1-92DD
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
// uses-cert: stamp GOLD FDF7-A264-6B0C-CB6C
class DspEepromEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port, the gate and the dispatcher, which must outlive the
    /// endpoint.
    // uses-cert: stamp GOLD C37E-5D14-F2FD-285A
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
