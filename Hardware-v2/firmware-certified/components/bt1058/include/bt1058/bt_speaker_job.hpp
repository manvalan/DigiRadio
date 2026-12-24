// uses-cert: stamp-file GOLD 4BB7-297E-B510-9B91
/// @file
/// The one order the session is carrying out.
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

#include "bt1058/bt_audio_kick.hpp"
#include "bt1058/bt_job_run.hpp"

namespace bt1058 {

/// Holds at most one order and keeps its end until taken. While it holds
/// one it is the only writer on the UART; without one it asks for the audio
/// of a connected speaker.
// uses-cert: stamp GOLD 0D6F-F1BB-02BC-8F1F
class BtSpeakerJob {
public:
    /// Starts the order; the one before it, if any, is dropped.
    void start(const BtOrder& order);

    /// The line of the order, or the request of audio when there is none.
    [[nodiscard]] std::optional<BtOutgoing> nextLine(
        core::Instant<core::ms> now) const;

    /// Records that the line of nextLine() was written.
    void markSent(BtCommandOwner owner, core::Instant<core::ms> now);

    /// Takes a line that is not OK or ERROR. The banner of a module that
    /// restarted ends the order as Aborted.
    void onEvent(const BtEvent& event);

    /// Takes the end of a line of the order.
    void onAnswer(BtAnswerOutcome outcome);

    /// Moves on to the time and to the state of the module.
    void tick(core::Instant<core::ms> now, A2dpState a2dp);

    /// Ends the order at once with the failure.
    void abort(BtJobFailure failure) noexcept;

    /// Winds the order down; see IBtJobRun::stop().
    void cancel();

    /// Whether an order is being carried out.
    [[nodiscard]] bool isExclusive() const noexcept;

    /// How the last order ended, until consumed.
    [[nodiscard]] const std::optional<BtJobReport>& report() const noexcept;

    /// The end was taken: forgets it.
    void consumeReport() noexcept;

    /// Lines of the module the orders could not read.
    [[nodiscard]] std::size_t discardedLines() const noexcept;

private:
    std::unique_ptr<IBtJobRun> run_;
    BtAudioKick audio_;
    std::optional<BtJobReport> report_;
    std::uint32_t silences_ = 0;
    std::size_t discarded_ = 0;
};

}  // namespace bt1058
