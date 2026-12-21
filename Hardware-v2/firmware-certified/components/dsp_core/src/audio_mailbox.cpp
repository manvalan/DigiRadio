// uses-cert: stamp-file GOLD 4461-D2DD-94BB-A297
/// @file
/// Hand over of audio commands from other tasks to the DSP task.

#include "dsp/audio_mailbox.hpp"

#include <algorithm>

namespace dsp {

// uses-cert: stamp GOLD D402-883F-BD5D-B29C
std::expected<AudioMailbox::Ticket, DspError> AudioMailbox::submit(
    AudioCommand command)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    Slot* slot = oldest(Stage::Free);
    if (slot == nullptr) {
        slot = oldest(Stage::Answered);
    }
    if (slot == nullptr) {
        return std::unexpected(DspError::Busy);
    }
    const Ticket ticket = following();
    *slot = Slot{Stage::Queued, ticket, command};
    return ticket;
}

// uses-cert: stamp GOLD B52B-304F-F476-1405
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
        if (slot != nullptr) {
            slot->abandoned = true;
        }
        return std::unexpected(DspError::Timeout);
    }
    slot->stage = Stage::Free;
    return slot->outcome;
}

// uses-cert: stamp GOLD CD27-8E7A-5A67-F37F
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

// uses-cert: stamp GOLD 9D13-E219-64A5-07FB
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

/// The ticket after the highest one given. A slot keeps its ticket until a
/// later command reuses it, so the highest is never lost. The mutex must be
/// held.
// uses-cert: stamp GOLD B9B5-CBF4-7A28-A7D7
AudioMailbox::Ticket AudioMailbox::following() const
{
    Ticket highest{};
    for (const Slot& slot : slots_) {
        highest = std::max(highest, slot.ticket);
    }
    return Ticket{static_cast<std::uint64_t>(highest) + 1};
}

/// The slot that holds this ticket, or none. The mutex must be held.
// uses-cert: stamp GOLD 532C-F1D9-56D8-AA45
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
// uses-cert: stamp GOLD F09B-F5BF-88A0-D038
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
