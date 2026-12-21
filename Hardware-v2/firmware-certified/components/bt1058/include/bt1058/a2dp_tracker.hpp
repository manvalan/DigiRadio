// uses-cert: stamp-file GOLD D442-CC42-C31E-D01F
/// @file
/// A2DP state of the BT1058 and the answer to the request of audio.
#pragma once

#include <cstdint>

#include "bt1058/bt_event.hpp"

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
    /// 4: audio is running.
    Streaming,
    /// 5: the audio is paused.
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
/// request is answered only by OK or ERROR.
// uses-cert: stamp GOLD 1EAE-198D-0EA5-E60E
class A2dpTracker {
public:
    /// Takes in one event of the module.
    void onEvent(const BtEvent& event) noexcept;

    /// Records that A2dpAudioOn was sent.
    void requestAudio() noexcept;

    /// The last state the module told.
    [[nodiscard]] A2dpState state() const noexcept;

    /// What became of the last request of audio.
    [[nodiscard]] AudioRequest audioRequest() const noexcept;

    /// Whether the state allows to ask for audio.
    [[nodiscard]] bool canStartAudio() const noexcept;

private:
    void takeState(std::uint32_t number) noexcept;
    void answerRequest(AudioRequest answer) noexcept;

    A2dpState state_ = A2dpState::Unknown;
    AudioRequest request_ = AudioRequest::None;
};

}  // namespace bt1058
