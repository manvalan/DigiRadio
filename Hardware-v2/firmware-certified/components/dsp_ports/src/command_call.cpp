// uses-cert: stamp-file GOLD AEDE-0BA0-B834-52D8
/// @file
/// One command for the DSP task, from submit to answer.

#include "dsp_ports/command_call.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD CF88-F73D-7F86-9C73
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
