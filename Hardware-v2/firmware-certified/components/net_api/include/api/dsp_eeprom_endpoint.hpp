// uses-cert: stamp-file GOLD DC4F-03A5-1066-8D1C
/// @file
/// The endpoint of the self boot EEPROM of the DSP.
#pragma once

#include "api/command_gate.hpp"
#include "api/u14_control.hpp"
#include "boot/endpoint.hpp"
#include "commands/command_dispatcher.hpp"

namespace api {

/// GET answers what is known and changes nothing; POST asks for one read,
/// with the token the dispatcher gives for that command over HTTP.
// uses-cert: stamp GOLD 45DD-6F74-4143-20B9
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

private:
    [[nodiscard]] boot::HttpResponse report(
        const boot::HttpRequest& request) const;
    [[nodiscard]] boot::HttpResponse read(const boot::HttpRequest& request);

    IU14Control& eeprom_;
    const ICommandGate& gate_;
    const commands::CommandDispatcher& dispatcher_;
};

}  // namespace api
