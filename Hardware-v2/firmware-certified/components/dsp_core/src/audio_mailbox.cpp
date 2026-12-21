// uses-cert: stamp-file GOLD 8F76-CA73-965C-5440
/// @file
/// Hand over of audio commands from other tasks to the DSP task.

#include "dsp/audio_mailbox.hpp"

#include <algorithm>

namespace dsp {

// uses-cert: stamp GOLD 46BE-EB3C-8E5B-81F5
std::expected<AudioMailbox::Ticket, DspError> AudioMailbox::submit(
    AudioCommand command)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    Slot* slot = oldest(Stage::Free);
    if (slot == nullptr) {
        return std::unexpected(DspError::Busy);
    }
    const Ticket ticket = following();
    *slot = Slot{Stage::Queued, ticket, command};
    return ticket;
}

// uses-cert: stamp GOLD 0C0E-41E8-3680-D4B0
std::expected<void, DspError> AudioMailbox::awaitResult(
    Ticket ticket, std::chrono::milliseconds timeout)
{
    std::unique_lock<std::mutex> lock(mutex_);
    answered_.wait_for(lock, timeout, [this, ticket] {
        const Slot* slot = find(ticket);
        return slot == nullptr || slot->stage == Stage::Answered;
    });
    Slot* slot = find(ticket);
    if (slot == nullptr || slot->stage != Stage::Answered) {
        return std::unexpected(giveUp(slot));
    }
    slot->stage = Stage::Free;
    return slot->outcome;
}

// uses-cert: stamp GOLD 51A8-06E7-9468-E869
std::optional<AudioMailbox::Pending> AudioMailbox::takeNext()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    Slot* slot = oldest(Stage::Queued);
    if (slot == nullptr) {
        return std::nullopt;
    }
    slot->stage = Stage::Taken;
    return Pending{slot->ticket, slot->command};
}

// uses-cert: stamp GOLD 0972-18CD-6646-5546
void AudioMailbox::complete(
    Ticket ticket, std::expected<void, DspError> outcome)
{
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        Slot* slot = find(ticket);
        if (slot == nullptr || slot->stage != Stage::Taken) {
            return;
        }
        slot->outcome = outcome;
        slot->stage = slot->abandoned ? Stage::Free : Stage::Answered;
    }
    answered_.notify_all();
}

/// Cancels a command still queued, so takeNext never gives it; a taken one
/// is only marked, for complete() to drop its answer. Says which happened.
/// The mutex must be held.
// uses-cert: stamp GOLD 254A-45B1-7EB6-56CF
DspError AudioMailbox::giveUp(Slot* slot)
{
    if (slot == nullptr) {
        return DspError::OutcomeUnknown;
    }
    if (slot->stage == Stage::Queued) {
        slot->stage = Stage::Free;
        return DspError::Timeout;
    }
    slot->abandoned = true;
    return DspError::OutcomeUnknown;
}

/// The ticket after the highest one given. A slot keeps its ticket until a
/// later command reuses it, so the highest is never lost. The mutex must be
/// held.
// uses-cert: stamp GOLD 53C7-5D99-34FD-8C77
AudioMailbox::Ticket AudioMailbox::following() const
{
    Ticket highest{};
    for (const Slot& slot : slots_) {
        highest = std::max(highest, slot.ticket);
    }
    return Ticket{static_cast<std::uint64_t>(highest) + 1};
}

/// The slot that holds this ticket, or none. The mutex must be held.
// uses-cert: stamp GOLD 0D17-3EF4-56DA-74CA
AudioMailbox::Slot* AudioMailbox::find(Ticket ticket)
{
    for (Slot& slot : slots_) {
        if (slot.stage != Stage::Free && slot.ticket == ticket) {
            return &slot;
        }
    }
    return nullptr;
}

/// Among the slots at this stage, the one of the lowest ticket, or none.
/// The mutex must be held.
// uses-cert: stamp GOLD 6688-671C-1544-020F
AudioMailbox::Slot* AudioMailbox::oldest(Stage stage)
{
    Slot* found = nullptr;
    for (Slot& slot : slots_) {
        if (slot.stage == stage
            && (found == nullptr || slot.ticket < found->ticket)) {
            found = &slot;
        }
    }
    return found;
}

}  // namespace dsp
