// uses-cert: stamp-file GOLD 33FA-860E-35A3-C212
/// @file
/// The command queue of the radio task.

#include "radio_shell/radio_mailbox.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 6686-17E1-EBFC-A6BF
RadioMailbox::RadioMailbox(IRadioSignals& signals,
                           const radio::IClockMs& clock) noexcept
    : signals_(signals), clock_(clock)
{
}

std::expected<radio::CommandStatus, radio_api::QueueFailure>
// uses-cert: stamp GOLD A8BA-4302-35EA-DEC2
RadioMailbox::submit(const radio::RadioCommand& command,
                     radio::Deadline deadline)
{
    if (now().atMs >= deadline.atMs) {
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

// uses-cert: stamp GOLD F845-A36D-2839-E11E
std::optional<TakenCommand> RadioMailbox::take(radio::WaitMs most)
{
    if (auto ready = claimNow()) {
        return ready;
    }
    signals_.waitWork(most);
    return claimNow();
}

// uses-cert: stamp GOLD 63A5-716C-25BE-C33C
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
// uses-cert: stamp GOLD D3D1-E644-EB17-A6F8
RadioMailbox::awaitReply(ReplySlot slot, radio::Deadline deadline)
{
    std::unique_lock lock(mutex_);
    std::optional<radio::CommandStatus> reply = slots_.collect(slot);
    for (auto at = now(); !reply && at.atMs < deadline.atMs; at = now()) {
        lock.unlock();
        signals_.waitReply(slot, {static_cast<std::uint32_t>(
                                     deadline.atMs - at.atMs)});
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

// uses-cert: stamp GOLD 8A77-10D6-588C-658D
std::optional<TakenCommand> RadioMailbox::claimNow()
{
    const std::lock_guard lock(mutex_);
    return slots_.claim(now());
}

// uses-cert: stamp GOLD 6D76-B1C3-083C-D174
radio::Deadline RadioMailbox::now() const
{
    return {clock_.nowMs()};
}

}  // namespace radio_shell
