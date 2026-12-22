// uses-cert: stamp-file GOLD 1F52-8475-8D3D-D938
/// @file
/// The requests of the mailbox.

#include "radio_shell/mailbox_slots.hpp"

#include <utility>

namespace radio_shell {

namespace {

/// Whether a arrived before b, also when the serials wrap.
// uses-cert: stamp GOLD 96A4-65C3-CDAB-AE50
bool isOlder(std::uint32_t a, std::uint32_t b) noexcept
{
    return static_cast<std::int32_t>(a - b) < 0;
}

}  // namespace

// uses-cert: stamp GOLD C911-3B96-4643-33EB
std::optional<CommandTicket> MailboxSlots::nextTicket() const noexcept
{
    for (std::size_t index = 0; index < slots_.size(); ++index) {
        if (slots_[index].state == SlotState::Free) {
            return CommandTicket{static_cast<ReplySlot>(index), nextSerial_};
        }
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD E6DA-E599-4FCB-BB79
void MailboxSlots::post(const CommandTicket& ticket,
                        const radio::RadioCommand& command,
                        radio::Deadline deadline)
{
    at(ticket.slot) = {SlotState::Queued, ticket.serial, deadline, command};
    nextSerial_ = ticket.serial + 1;
}

// uses-cert: stamp GOLD 3DFD-33B4-6E96-233D
std::optional<TakenCommand> MailboxSlots::claim(radio::Deadline now)
{
    Slot* const next = oldest(now);
    if (next == nullptr) {
        return std::nullopt;
    }
    next->state = SlotState::Running;
    const auto index = static_cast<ReplySlot>(next - slots_.data());
    return TakenCommand{{index, next->serial}, next->command};
}

// uses-cert: stamp GOLD 8A5F-17AD-089C-2C91
bool MailboxSlots::finish(ReplySlot slot, const radio::CommandStatus& status)
{
    Slot& held = at(slot);
    if (held.state != SlotState::Running) {
        held.state = SlotState::Free;
        return false;
    }
    held.state = SlotState::Done;
    held.reply = status;
    return true;
}

// uses-cert: stamp GOLD C0AE-2938-0ADE-2253
std::optional<radio::CommandStatus> MailboxSlots::collect(ReplySlot slot)
{
    Slot& held = at(slot);
    if (held.state != SlotState::Done) {
        return std::nullopt;
    }
    held.state = SlotState::Free;
    return std::exchange(held.reply, std::nullopt);
}

// uses-cert: stamp GOLD 159C-01F4-0C80-4BC8
std::optional<radio::CommandStatus> MailboxSlots::abandon(ReplySlot slot)
{
    if (at(slot).state == SlotState::Running) {
        at(slot).state = SlotState::Abandoned;
        return std::nullopt;
    }
    const auto reply = collect(slot);
    at(slot).state = SlotState::Free;
    return reply;
}

// uses-cert: stamp GOLD 0214-D36F-F40E-D997
MailboxSlots::Slot& MailboxSlots::at(ReplySlot slot) noexcept
{
    return slots_[std::to_underlying(slot)];
}

// uses-cert: stamp GOLD 9CAE-0264-DB95-56C1
MailboxSlots::Slot* MailboxSlots::oldest(radio::Deadline now) noexcept
{
    Slot* found = nullptr;
    for (Slot& each : slots_) {
        const bool waits = each.state == SlotState::Queued &&
                           now.atMs < each.deadline.atMs;
        if (waits && (!found || isOlder(each.serial, found->serial))) {
            found = &each;
        }
    }
    return found;
}

}  // namespace radio_shell
