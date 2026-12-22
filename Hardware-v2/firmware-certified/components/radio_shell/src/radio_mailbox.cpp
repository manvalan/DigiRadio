// uses-cert: stamp-file GOLD 7FCC-4382-7B73-465F
/// @file
/// The command queue of the radio task.

#include "radio_shell/radio_mailbox.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD C632-F244-1D14-3D01
RadioMailbox::RadioMailbox(IRadioSignals& signals,
                           const core::IMonotonicClock& clock) noexcept
    : signals_(signals), clock_(clock)
{
}

std::expected<radio::CommandStatus, radio_api::QueueFailure>
// uses-cert: stamp GOLD 5006-13F0-4DD4-F3A2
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

// uses-cert: stamp GOLD 5092-C28C-79B9-5961
std::optional<TakenCommand> RadioMailbox::take(core::Delay<core::ms> most)
{
    if (auto ready = claimNow()) {
        return ready;
    }
    signals_.waitWork(most);
    return claimNow();
}

// uses-cert: stamp GOLD 037C-DEE4-1BA2-C695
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
// uses-cert: stamp GOLD ADA0-5D55-F80F-5B2B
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

// uses-cert: stamp GOLD A66B-59D5-791F-CE72
std::optional<TakenCommand> RadioMailbox::claimNow()
{
    const std::lock_guard lock(mutex_);
    return slots_.claim(now());
}

// uses-cert: stamp GOLD F26E-1599-748B-DCA5
core::Instant<core::ms> RadioMailbox::now() const
{
    return clock_.now();
}

}  // namespace radio_shell
