// uses-cert: stamp-file GOLD 45C9-E8E6-DB0E-2D64
/// @file
/// A2DP state of the BT1058 and the answer to the request of audio.
#pragma once

#include <cstdint>

#include "bt1058/bt_command_channel.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_stream_record.hpp"

namespace bt1058 {

/// A2DP state, as the last +A2DPSTAT said it.
enum class A2dpState {
    /// No +A2DPSTAT has arrived yet.
    Unknown,
    /// 0: the module does not support it.
    Unsupported,
    /// 1: waiting for a connection.
    Standby,
    /// 2: a connection is being made.
    Connecting,
    /// 3: connected, no audio.
    Connected,
    /// 4 and 5: audio is running.
    Streaming,
    /// The audio is paused. No number of the module is read as this.
    Paused,
};

/// What became of the request to start the audio.
enum class AudioRequest {
    /// Audio was never asked.
    None,
    /// Asked, and no answer yet.
    Pending,
    /// The module said OK.
    Accepted,
    /// The module said ERROR.
    Refused,
};

/// Follows the events of the module. The state changes only with
/// +A2DPSTAT. The reply format of A2DPAUDIO is not known, so a pending
/// request is answered only by the end of its own command, as the
/// BtCommandChannel tells it: an OK or ERROR line alone answers nothing.
// uses-cert: stamp GOLD 6984-A061-E01E-F7D6
class A2dpTracker {
public:
    /// Takes in one event of the module: the state and the stream format.
    void onEvent(const BtEvent& event) noexcept;

    /// Records that A2dpAudioOn was sent.
    void requestAudio() noexcept;

    /// How the command of the request of audio ended; to be called only
    /// for an answer owned by Audio. Ignored when nothing is pending.
    void onAudioAnswer(BtAnswerOutcome outcome) noexcept;

    /// The audio clock of the DSP, as it is for the next events.
    void seeDspClock(DspClock clock) noexcept;

    /// The module was switched off or restarted: forgets the state, the
    /// request and the stream.
    void forgetModule() noexcept;

    /// The module restarts: forgets the format of the stream.
    void forgetFormat() noexcept;

    /// The last state the module told.
    [[nodiscard]] A2dpState state() const noexcept;

    /// What became of the last request of audio.
    [[nodiscard]] AudioRequest audioRequest() const noexcept;

    /// The format the module told by itself.
    [[nodiscard]] const BtStreamFormat& format() const noexcept;

    /// The format, and whether the module streamed without a clock.
    [[nodiscard]] const boot::BtStreamReport& stream() const noexcept;

    /// Whether the state allows to ask for audio.
    [[nodiscard]] bool canStartAudio() const noexcept;

private:
    void takeState(std::uint32_t number) noexcept;

    A2dpState state_ = A2dpState::Unknown;
    AudioRequest request_ = AudioRequest::None;
    BtStreamRecord stream_;
};

}  // namespace bt1058
