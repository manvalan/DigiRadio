// uses-cert: stamp-file GOLD 8DEA-9C2A-92C2-939C
/// @file
/// Hand over of audio commands from other tasks to the DSP task.

#include "dsp/audio_mailbox.hpp"

#include <algorithm>

namespace dsp {

// uses-cert: stamp GOLD FB7E-46E8-B6E2-78F1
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

// uses-cert: stamp GOLD 844E-932E-D519-DF58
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

// uses-cert: stamp GOLD 1BFF-1F99-4C73-D74E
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

// uses-cert: stamp GOLD DA67-B3CC-70AC-6328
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

// uses-cert: stamp GOLD 08FC-A457-C52A-9EF1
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
// uses-cert: stamp GOLD 2786-A056-4D2B-A58B
void AudioMailbox::settle(Slot& slot, std::expected<void, DspError> outcome)
{
    slot.outcome = outcome;
    slot.stage = slot.abandoned ? Stage::Free : Stage::Answered;
}

/// Cancels a command still queued, so takeNext never gives it; a taken one
/// is only marked, for complete() to drop its answer. Says which happened.
/// The mutex must be held.
// uses-cert: stamp GOLD 8E18-E71B-54BC-3D87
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
// uses-cert: stamp GOLD 6420-618D-61DC-4111
AudioMailbox::Ticket AudioMailbox::following() const
{
    Ticket highest{};
    for (const Slot& slot : slots_) {
        highest = std::max(highest, slot.ticket);
    }
    return Ticket{static_cast<std::uint64_t>(highest) + 1};
}

/// The slot that holds this ticket, or none. The mutex must be held.
// uses-cert: stamp GOLD A765-C319-FE40-FC71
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
// uses-cert: stamp GOLD AB2D-7387-FCCD-E27C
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
