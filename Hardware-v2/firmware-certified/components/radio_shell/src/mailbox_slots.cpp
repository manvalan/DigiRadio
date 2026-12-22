// uses-cert: stamp-file GOLD 056C-F22B-F488-18BB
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

// uses-cert: stamp GOLD B72A-8A46-F3F8-FDB5
std::optional<CommandTicket> MailboxSlots::nextTicket() const noexcept
{
    for (std::size_t index = 0; index < slots_.size(); ++index) {
        if (slots_[index].state == SlotState::Free) {
            return CommandTicket{static_cast<ReplySlot>(index), nextSerial_};
        }
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 0404-F5E0-2227-07A9
void MailboxSlots::post(const CommandTicket& ticket,
                        const radio::RadioCommand& command,
                        core::Instant<core::ms> deadline)
{
    at(ticket.slot) = {SlotState::Queued, ticket.serial, deadline, command};
    nextSerial_ = ticket.serial + 1;
}

// uses-cert: stamp GOLD 4EBE-9F95-DA63-605D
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

// uses-cert: stamp GOLD 8B19-7CEC-92C8-39A2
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

// uses-cert: stamp GOLD 5CD2-3BE8-0AD0-28B1
std::optional<radio::CommandStatus> MailboxSlots::collect(ReplySlot slot)
{
    Slot& held = at(slot);
    if (held.state != SlotState::Done) {
        return std::nullopt;
    }
    held.state = SlotState::Free;
    return std::exchange(held.reply, std::nullopt);
}

// uses-cert: stamp GOLD 9103-BC5A-983D-D9D0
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

// uses-cert: stamp GOLD 7558-DC75-2119-0105
MailboxSlots::Slot& MailboxSlots::at(ReplySlot slot) noexcept
{
    return slots_[std::to_underlying(slot)];
}

// uses-cert: stamp GOLD A58A-D012-A9E7-940A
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
