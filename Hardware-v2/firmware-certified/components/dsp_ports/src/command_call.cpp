// uses-cert: stamp-file GOLD 824D-FDF7-8C0E-F9A1
/// @file
/// One command for the DSP task, from submit to answer.

#include "dsp_ports/command_call.hpp"

#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 3422-D3C1-5A6B-D36F
std::expected<void, dsp::DspError> carryOut(
    dsp::AudioMailbox& mailbox, dsp::AudioCommand command)
{
    return mailbox.submit(command).and_then(
        [&mailbox](dsp::AudioMailbox::Ticket ticket) {
            return mailbox.awaitResult(ticket, kCommandTimeout);
        });
}

}  // namespace dsp_ports
