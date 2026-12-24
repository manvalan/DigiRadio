// uses-cert: stamp-file GOLD E157-7816-01B0-3BF0
/// @file
/// Hand over of audio commands from other tasks to the DSP task.

#include "dsp/audio_mailbox.hpp"

#include <algorithm>

namespace dsp {

// uses-cert: stamp GOLD 4EC4-C002-D180-A218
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

// uses-cert: stamp GOLD 11BD-AAA0-7A63-77DC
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

// uses-cert: stamp GOLD 2B9E-76F2-C1AE-5370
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

// uses-cert: stamp GOLD 0901-B269-4EDC-F78D
void AudioMailbox::complete(
    Ticket ticket, std::expected<void, DspError> outcome)
{
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        Slot* slot = find(ticket);
        if (slot == nullptr || slot->stage != Stage::Taken) {
            return;
        }
        settle(*slot, outcome);
    }
    answered_.notify_all();
}

// uses-cert: stamp GOLD 24D1-450E-1041-BBBD
void AudioMailbox::abandonInFlight(DspError cause)
{
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        for (Slot& slot : slots_) {
            if (slot.stage == Stage::Queued || slot.stage == Stage::Taken) {
                settle(slot, std::unexpected(cause));
            }
        }
    }
    answered_.notify_all();
}

/// Gives a command its answer; nobody keeps it if the waiter gave up. The
/// mutex must be held.
// uses-cert: stamp GOLD 7A18-7CD9-0992-DFCA
void AudioMailbox::settle(Slot& slot, std::expected<void, DspError> outcome)
{
    slot.outcome = outcome;
    slot.stage = slot.abandoned ? Stage::Free : Stage::Answered;
}

/// Cancels a command still queued, so takeNext never gives it; a taken one
/// is only marked, for complete() to drop its answer. Says which happened.
/// The mutex must be held.
// uses-cert: stamp GOLD 8304-6ED3-18B4-3135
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
// uses-cert: stamp GOLD 9B1D-C328-D0FC-D419
AudioMailbox::Ticket AudioMailbox::following() const
{
    Ticket highest{};
    for (const Slot& slot : slots_) {
        highest = std::max(highest, slot.ticket);
    }
    return Ticket{static_cast<std::uint64_t>(highest) + 1};
}

/// The slot that holds this ticket, or none. The mutex must be held.
// uses-cert: stamp GOLD 42D7-A3A8-54C7-BD0F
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
// uses-cert: stamp GOLD AB95-F868-0982-FA74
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
