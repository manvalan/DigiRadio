// uses-cert: stamp-file GOLD 3B3B-4327-4AAC-F9CA
/// @file
/// A2DP state of the BT1058.

#include "bt1058/a2dp_tracker.hpp"

#include <array>
#include <cstdint>

namespace bt1058 {

// uses-cert: stamp GOLD BBA5-29E0-08AD-8750
void A2dpTracker::onEvent(const BtEvent& event) noexcept
{
    switch (event.kind) {
        case BtEventKind::A2dpStatus:
            takeState(event.number);
            break;
        case BtEventKind::Ok:
            answerRequest(AudioRequest::Accepted);
            break;
        case BtEventKind::Error:
            answerRequest(AudioRequest::Refused);
            break;
        default:
            break;
    }
}

// uses-cert: stamp GOLD 293A-24DD-EE5E-D660
void A2dpTracker::requestAudio() noexcept
{
    request_ = AudioRequest::Pending;
}

// uses-cert: stamp GOLD 8E18-CDA2-38A3-0FB5
A2dpState A2dpTracker::state() const noexcept { return state_; }

// uses-cert: stamp GOLD A57B-5C69-D180-DB87
AudioRequest A2dpTracker::audioRequest() const noexcept
{
    return request_;
}

// uses-cert: stamp GOLD DE5D-63C7-D9B7-7864
bool A2dpTracker::canStartAudio() const noexcept
{
    return state_ == A2dpState::Connected || state_ == A2dpState::Paused;
}

// uses-cert: stamp GOLD 4864-E944-1332-476D
void A2dpTracker::takeState(std::uint32_t number) noexcept
{
    constexpr auto kStates = std::to_array<A2dpState>(
        {A2dpState::Unsupported, A2dpState::Standby, A2dpState::Connecting,
         A2dpState::Connected, A2dpState::Streaming, A2dpState::Paused});
    if (number < kStates.size()) {
        state_ = kStates[number];
    }
}

// uses-cert: stamp GOLD CAA9-F8A9-BABD-BB5F
void A2dpTracker::answerRequest(AudioRequest answer) noexcept
{
    if (request_ == AudioRequest::Pending) {
        request_ = answer;
    }
}

}  // namespace bt1058
