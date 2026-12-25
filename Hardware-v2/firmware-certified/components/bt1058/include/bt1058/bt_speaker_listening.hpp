// uses-cert: stamp-file GOLD EEBE-4B2A-349B-F5E4
/// @file
/// Whether the Bluetooth speaker is listening: the link of +A2DPSTAT with
/// the play and pause the speaker asked. No input or output.
#pragma once

#include <cstdint>
#include <optional>

#include "boot/speaker_listening.hpp"
#include "bt1058/a2dp_tracker.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_remote_cells.hpp"
#include "core/point.hpp"

namespace bt1058 {

/// What the speaker last asked of the playback.
enum class PlayIntent : std::uint8_t { None, Play, Pause };

/// What a line asks: +CTPLAY, +CTPAUSE, +CTSTOP, or +PLAYSTAT with 0
/// (stopped), 1 (playing) or 2 (paused). Nothing for any other line.
[[nodiscard]] std::optional<PlayIntent> playIntentOf(
    const BtEvent& event) noexcept;

/// The state of the speaker from the A2DP state and the last intent.
[[nodiscard]] SpeakerListening speakerListeningOf(A2dpState link,
                                                  PlayIntent intent) noexcept;

/// Keeps the last intent of the speaker while its link lasts.
// uses-cert: stamp GOLD FB7F-1342-E749-111E
class SpeakerIntent {
public:
    /// Takes in one line of the module.
    void onEvent(const BtEvent& event) noexcept;

    /// Forgets the intent when the link drops.
    void seeLink(A2dpState link) noexcept;

    /// The last intent.
    [[nodiscard]] PlayIntent intent() const noexcept;

private:
    PlayIntent intent_ = PlayIntent::None;
    A2dpState link_ = A2dpState::Unknown;
};

/// The side of the task of the module: hears the speaker and publishes its
/// state in the cell.
// uses-cert: stamp GOLD B55D-463B-57DC-0A63
class SpeakerWatch {
public:
    /// Publishes into the cell, which must outlive the watch.
    explicit SpeakerWatch(BtListeningCell& cell) noexcept;

    /// Takes in one line of the module.
    void hear(const BtEvent& event) noexcept;

    /// Publishes the state for this A2DP state, at this instant.
    void publish(A2dpState link, core::Instant<core::ms> now) noexcept;

    /// The service stops: forgets the intent and publishes Unknown.
    void forget() noexcept;

private:
    SpeakerIntent intent_;
    BtListeningCell& cell_;
};

}  // namespace bt1058
