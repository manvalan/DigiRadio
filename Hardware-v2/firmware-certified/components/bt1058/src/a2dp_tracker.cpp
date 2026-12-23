// uses-cert: stamp-file GOLD C8A9-69F8-2D87-09CC
/// @file
/// A2DP state of the BT1058.

#include "bt1058/a2dp_tracker.hpp"

#include <array>
#include <cstdint>

namespace bt1058 {

// uses-cert: stamp GOLD 3300-8A4B-E984-2C6D
void A2dpTracker::onEvent(const BtEvent& event) noexcept
{
    if (event.kind == BtEventKind::A2dpStatus) {
        takeState(event.number);
    }
}

// uses-cert: stamp GOLD 7A52-9066-74A7-E3B7
void A2dpTracker::onAudioAnswer(BtAnswerOutcome outcome) noexcept
{
    if (request_ != AudioRequest::Pending) {
        return;
    }
    request_ = outcome == BtAnswerOutcome::Ok ? AudioRequest::Accepted
                                              : AudioRequest::Refused;
}

// uses-cert: stamp GOLD 0304-813E-8038-E6B5
void A2dpTracker::forgetModule() noexcept
{
    state_ = A2dpState::Unknown;
    request_ = AudioRequest::None;
}

// uses-cert: stamp GOLD 3E08-8D02-CA49-8A44
void A2dpTracker::requestAudio() noexcept
{
    request_ = AudioRequest::Pending;
}

// uses-cert: stamp GOLD 7A5D-6941-5622-DCB1
A2dpState A2dpTracker::state() const noexcept { return state_; }

// uses-cert: stamp GOLD EAF8-045F-AAB0-308A
AudioRequest A2dpTracker::audioRequest() const noexcept
{
    return request_;
}

// uses-cert: stamp GOLD 6B6A-CA9F-582C-26EB
bool A2dpTracker::canStartAudio() const noexcept
{
    return state_ == A2dpState::Connected || state_ == A2dpState::Paused;
}

// uses-cert: stamp GOLD D512-27CF-CA5D-3309
void A2dpTracker::takeState(std::uint32_t number) noexcept
{
    // il manuale dice 5 = paused; osservato 5 = streaming su V2.1.2
    // (scheda 3, 22/12/2026)
    constexpr auto kStates = std::to_array<A2dpState>(
        {A2dpState::Unsupported, A2dpState::Standby, A2dpState::Connecting,
         A2dpState::Connected, A2dpState::Streaming,
         A2dpState::Streaming});
    if (number < kStates.size()) {
        state_ = kStates[number];
    }
}

}  // namespace bt1058
