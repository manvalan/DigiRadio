// uses-cert: stamp-file GOLD 7C8B-042C-01D4-A751
/// @file
/// Hand over of audio commands from other tasks to the DSP task.
#pragma once

#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>

#include "dsp/audio_command.hpp"
#include "dsp/audio_mailbox_constants.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Bounded queue of commands and their answers. Any task submits and waits;
/// only the DSP task takes and completes. It never touches the chip.
// uses-cert: stamp GOLD C519-CED9-DE85-3EE9
class AudioMailbox {
public:
    /// Name of one submitted command; it is never given twice.
    enum class Ticket : std::uint64_t {};

    /// A command the DSP task has to carry out.
    // uses-cert: stamp GOLD F86D-3582-5C4A-1F2C
    struct Pending {
        /// What complete() is told.
        Ticket ticket;
        /// What to do.
        AudioCommand command;
    };

    /// Queues a command. The caller collects its answer with awaitResult.
    /// Busy when kAudioMailboxCapacity commands are unanswered; answers
    /// nobody collected give up their room, oldest first.
    [[nodiscard]] std::expected<Ticket, DspError> submit(
        AudioCommand command);

    /// Waits for the answer and collects it, once. Without one in time:
    /// Timeout means the command was still queued, is now cancelled and is
    /// never carried out; OutcomeUnknown means it was in progress and may
    /// or may not take effect, its answer being dropped. OutcomeUnknown is
    /// also given for a ticket no longer held, such as an answer that gave
    /// up its room.
    [[nodiscard]] std::expected<void, DspError> awaitResult(
        Ticket ticket, std::chrono::milliseconds timeout);

    /// Takes the oldest waiting command, if any.
    [[nodiscard]] std::optional<Pending> takeNext();

    /// Answers a command that was taken.
    void complete(Ticket ticket, std::expected<void, DspError> outcome);

private:
    /// Where the command of a slot stands.
    enum class Stage : std::uint8_t { Free, Queued, Taken, Answered };

    /// Room for one command and its answer.
    // uses-cert: stamp GOLD 9142-A64A-E57C-0D94
    struct Slot {
        /// Where its command stands.
        Stage stage = Stage::Free;
        /// Ticket of the last command held, kept when the slot is free.
        Ticket ticket{};
        /// The command held.
        AudioCommand command{Mute{}};
        /// Its answer, once Answered.
        std::expected<void, DspError> outcome{};
        /// Its waiter gave up while it was taken: the answer is not kept.
        bool abandoned = false;
    };

    [[nodiscard]] static DspError giveUp(Slot* slot);
    [[nodiscard]] Ticket following() const;
    [[nodiscard]] Slot* find(Ticket ticket);
    [[nodiscard]] Slot* oldest(Stage stage);

    std::mutex mutex_;
    std::condition_variable answered_;
    std::array<Slot, kAudioMailboxCapacity> slots_{};
};

}  // namespace dsp
