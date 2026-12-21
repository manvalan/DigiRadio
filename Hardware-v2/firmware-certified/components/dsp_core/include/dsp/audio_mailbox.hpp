// uses-cert: stamp-file GOLD CDBE-7891-7013-B3BB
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
// uses-cert: stamp GOLD 1788-9C6D-DC9E-587C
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

    /// Waits for the answer and collects it, once. Timeout when there is
    /// none in time: the command stays queued and may still be carried out,
    /// but its answer is dropped.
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
    // uses-cert: stamp GOLD 31F8-16C6-0FFF-F3C9
    struct Slot {
        /// Where its command stands.
        Stage stage = Stage::Free;
        /// Ticket of the last command held, kept when the slot is free.
        Ticket ticket{};
        /// The command held.
        AudioCommand command{Mute{}};
        /// Its answer, once Answered.
        std::expected<void, DspError> outcome{};
        /// Its waiter gave up: the answer is not kept.
        bool abandoned = false;
    };

    [[nodiscard]] Ticket following() const;
    [[nodiscard]] Slot* find(Ticket ticket);
    [[nodiscard]] Slot* oldest(Stage stage);

    std::mutex mutex_;
    std::condition_variable answered_;
    std::array<Slot, kAudioMailboxCapacity> slots_{};
};

}  // namespace dsp
