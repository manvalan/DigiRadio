// uses-cert: stamp-file GOLD 1188-BEBA-7BB5-3481
/// @file
/// One command for the DSP task, from submit to answer.

#include "dsp_ports/command_call.hpp"

#include <algorithm>
#include <thread>
#include <type_traits>
#include <utility>
#include <variant>

#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

/// Looks until the state is the wanted one or the patience ends.
// uses-cert: stamp GOLD E910-E8F4-9DF3-7A2B
bool comesIntoForce(const Confirmation& confirmation)
{
    const auto end =
        std::chrono::steady_clock::now() + confirmation.patience;
    while (!confirmation.inForce()) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= end) {
            return false;
        }
        std::this_thread::sleep_until(std::min(end, now + kConfirmPoll));
    }
    return true;
}

}  // namespace

// uses-cert: stamp GOLD AE56-0726-8727-422C
std::chrono::milliseconds mixerCommandWait(const dsp::AudioCommand& command)
{
    return std::visit(
        [](const auto& wanted) {
            using Wanted = std::remove_cvref_t<decltype(wanted)>;
            if constexpr (std::is_same_v<Wanted, dsp::Mute>
                          || std::is_same_v<Wanted, dsp::Unmute>) {
                return kSwitchCommandTimeout;
            } else if constexpr (std::is_same_v<Wanted, dsp::SetVolumeDb>) {
                return kVolumeTimeout;
            } else {
                return kSoundCommandTimeout;
            }
        },
        command);
}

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

// uses-cert: stamp GOLD 1829-218C-3260-ECFD
std::expected<void, dsp::DspError> carryOutAndConfirm(
    dsp::AudioMailbox& mailbox, dsp::AudioCommand command,
    std::chrono::milliseconds timeout, const Confirmation& confirmation)
{
    return carryOut(mailbox, std::move(command), timeout)
        .or_else([&confirmation](dsp::DspError cause)
                     -> std::expected<void, dsp::DspError> {
            if (cause == dsp::DspError::OutcomeUnknown
                && confirmation.patience > std::chrono::milliseconds::zero()
                && comesIntoForce(confirmation)) {
                return {};
            }
            return std::unexpected(cause);
        });
}

}  // namespace dsp_ports
