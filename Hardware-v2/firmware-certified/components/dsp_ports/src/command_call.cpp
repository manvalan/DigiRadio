// uses-cert: stamp-file GOLD 7765-30DC-6072-A9B1
/// @file
/// One command for the DSP task, from submit to answer.

#include "dsp_ports/command_call.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD C911-A3A2-16BF-AA22
std::expected<void, dsp::DspError> carryOut(
    dsp::AudioMailbox& mailbox, dsp::AudioCommand command,
    std::chrono::milliseconds timeout)
{
    return mailbox.submit(command).and_then(
        [&mailbox, timeout](dsp::AudioMailbox::Ticket ticket) {
            return mailbox.awaitResult(ticket, timeout);
        });
}

}  // namespace dsp_ports
