// uses-cert: stamp-file GOLD 8B86-6619-95D4-AF58
/// @file
/// A2DP state of the BT1058.

#include "bt1058/a2dp_tracker.hpp"

#include <array>
#include <cstdint>

namespace bt1058 {

// uses-cert: stamp GOLD 166C-3418-9740-0CDF
void A2dpTracker::onEvent(const BtEvent& event) noexcept
{
    stream_.onEvent(event);
    if (event.kind == BtEventKind::A2dpStatus) {
        takeState(event.number);
    }
}

// uses-cert: stamp GOLD F17D-DB6A-5006-769E
void A2dpTracker::onAudioAnswer(BtAnswerOutcome outcome) noexcept
{
    if (request_ != AudioRequest::Pending) {
        return;
    }
    request_ = outcome == BtAnswerOutcome::Ok ? AudioRequest::Accepted
                                              : AudioRequest::Refused;
}

// uses-cert: stamp GOLD 8797-5CBB-6457-90DD
void A2dpTracker::forgetModule() noexcept
{
    state_ = A2dpState::Unknown;
    request_ = AudioRequest::None;
    stream_.forgetModule();
}

// uses-cert: stamp GOLD AAC1-D746-2276-BCF8
void A2dpTracker::forgetFormat() noexcept { stream_.forgetFormat(); }

// uses-cert: stamp GOLD A287-F837-A3BF-7B75
void A2dpTracker::requestAudio() noexcept
{
    request_ = AudioRequest::Pending;
}

// uses-cert: stamp GOLD DD47-6E62-B308-CD56
A2dpState A2dpTracker::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 0A87-F0DF-4E34-29D7
AudioRequest A2dpTracker::audioRequest() const noexcept
{
    return request_;
}

// uses-cert: stamp GOLD F511-BBF5-C02E-E985
void A2dpTracker::seeDspClock(DspClock clock) noexcept
{
    stream_.seeDspClock(clock);
}

// uses-cert: stamp GOLD 8F3E-1914-9E47-7335
const BtStreamFormat& A2dpTracker::format() const noexcept
{
    return stream_.report().format;
}

// uses-cert: stamp GOLD 26E6-BE93-9B60-5DAC
const boot::BtStreamReport& A2dpTracker::stream() const noexcept
{
    return stream_.report();
}

// uses-cert: stamp GOLD FF15-C555-58E0-227F
bool A2dpTracker::canStartAudio() const noexcept
{
    return state_ == A2dpState::Connected || state_ == A2dpState::Paused;
}

// uses-cert: stamp GOLD BA95-1B09-665C-93A7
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
