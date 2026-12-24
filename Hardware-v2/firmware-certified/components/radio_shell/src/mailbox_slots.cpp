// uses-cert: stamp-file GOLD 390E-2658-08B9-CF9D
/// @file
/// The requests of the mailbox.

#include "radio_shell/mailbox_slots.hpp"

#include <utility>

namespace radio_shell {

namespace {

/// Whether a arrived before b, also when the serials wrap.
// uses-cert: stamp GOLD D154-4C2A-2670-4B1E
bool isOlder(std::uint32_t a, std::uint32_t b) noexcept
{
    return static_cast<std::int32_t>(a - b) < 0;
}

}  // namespace

// uses-cert: stamp GOLD 713F-2EBF-1AF1-CBE2
std::optional<CommandTicket> MailboxSlots::nextTicket() const noexcept
{
    for (std::size_t index = 0; index < slots_.size(); ++index) {
        if (slots_[index].state == SlotState::Free) {
            return CommandTicket{static_cast<ReplySlot>(index), nextSerial_};
        }
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 85C9-6CB8-96F1-458C
void MailboxSlots::post(const CommandTicket& ticket,
                        const radio::RadioCommand& command,
                        core::Instant<core::ms> deadline)
{
    at(ticket.slot) = {SlotState::Queued, ticket.serial, deadline, command};
    nextSerial_ = ticket.serial + 1;
}

// uses-cert: stamp GOLD C427-CFCE-8D6A-3925
std::optional<TakenCommand> MailboxSlots::claim(core::Instant<core::ms> now)
{
    Slot* const next = oldest(now);
    if (next == nullptr) {
        return std::nullopt;
    }
    next->state = SlotState::Running;
    const auto index = static_cast<ReplySlot>(next - slots_.data());
    return TakenCommand{{index, next->serial}, next->command};
}

// uses-cert: stamp GOLD 4503-DD61-95EC-0A48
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

// uses-cert: stamp GOLD FF37-65ED-FC5B-CDEA
std::optional<radio::CommandStatus> MailboxSlots::collect(ReplySlot slot)
{
    Slot& held = at(slot);
    if (held.state != SlotState::Done) {
        return std::nullopt;
    }
    held.state = SlotState::Free;
    return std::exchange(held.reply, std::nullopt);
}

// uses-cert: stamp GOLD D42D-E68B-C80A-D459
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

// uses-cert: stamp GOLD B48C-C636-0C19-91B1
MailboxSlots::Slot& MailboxSlots::at(ReplySlot slot) noexcept
{
    return slots_[std::to_underlying(slot)];
}

// uses-cert: stamp GOLD CBCD-41ED-2AF6-8FCE
MailboxSlots::Slot* MailboxSlots::oldest(core::Instant<core::ms> now) noexcept
{
    Slot* found = nullptr;
    for (Slot& each : slots_) {
        const bool waits = each.state == SlotState::Queued &&
                           now < each.deadline;
        if (waits && (!found || isOlder(each.serial, found->serial))) {
            found = &each;
        }
    }
    return found;
}

}  // namespace radio_shell
