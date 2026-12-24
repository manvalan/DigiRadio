// uses-cert: stamp-file GOLD AD24-D451-60AD-DC59
/// @file
/// The command queue of the radio task.

#include "radio_shell/radio_mailbox.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD E4DE-82AB-771C-29D9
RadioMailbox::RadioMailbox(IRadioSignals& signals,
                           const core::IMonotonicClock& clock) noexcept
    : signals_(signals), clock_(clock)
{
}

std::expected<radio::CommandStatus, radio_api::QueueFailure>
// uses-cert: stamp GOLD 713C-91EF-4154-C42D
RadioMailbox::submit(const radio::RadioCommand& command,
                     core::Instant<core::ms> deadline)
{
    if (now() >= deadline) {
        return std::unexpected(radio_api::QueueFailure::Timeout);
    }
    std::unique_lock lock(mutex_);
    const auto ticket = slots_.nextTicket();
    if (!ticket) {
        return std::unexpected(radio_api::QueueFailure::Full);
    }
    slots_.post(*ticket, command, deadline);
    lock.unlock();
    signals_.raiseWork();
    return awaitReply(ticket->slot, deadline);
}

// uses-cert: stamp GOLD 9AF4-5CA5-1D28-655D
std::optional<TakenCommand> RadioMailbox::take(core::Delay<core::ms> most)
{
    if (auto ready = claimNow()) {
        return ready;
    }
    signals_.waitWork(most);
    return claimNow();
}

// uses-cert: stamp GOLD 9223-F4AE-1EA3-FC19
void RadioMailbox::complete(const CommandTicket& ticket,
                            const radio::CommandStatus& status)
{
    std::unique_lock lock(mutex_);
    const bool awaited = slots_.finish(ticket.slot, status);
    lock.unlock();
    if (awaited) {
        signals_.raiseReply(ticket.slot);
    }
}

std::expected<radio::CommandStatus, radio_api::QueueFailure>
// uses-cert: stamp GOLD 1731-CB1E-5579-960A
RadioMailbox::awaitReply(ReplySlot slot, core::Instant<core::ms> deadline)
{
    std::unique_lock lock(mutex_);
    std::optional<radio::CommandStatus> reply = slots_.collect(slot);
    for (auto at = now(); !reply && at < deadline; at = now()) {
        lock.unlock();
        signals_.waitReply(slot, deadline - at);
        lock.lock();
        reply = slots_.collect(slot);
    }
    if (!reply) {
        reply = slots_.abandon(slot);
    }
    if (!reply) {
        return std::unexpected(radio_api::QueueFailure::Timeout);
    }
    return *reply;
}

// uses-cert: stamp GOLD 2EAB-487C-8115-364B
std::optional<TakenCommand> RadioMailbox::claimNow()
{
    const std::lock_guard lock(mutex_);
    return slots_.claim(now());
}

// uses-cert: stamp GOLD 0F11-46AF-2FC6-FC73
core::Instant<core::ms> RadioMailbox::now() const
{
    return clock_.now();
}

}  // namespace radio_shell
