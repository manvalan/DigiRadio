// uses-cert: stamp-file GOLD 8915-3674-1393-6A8D
/// @file
/// A2DP state of the BT1058.

#include "bt1058/a2dp_tracker.hpp"

#include <array>
#include <cstdint>

namespace bt1058 {

// uses-cert: stamp GOLD 89CD-7F8B-3454-5E64
void A2dpTracker::onEvent(const BtEvent& event) noexcept
{
    stream_.onEvent(event);
    if (event.kind == BtEventKind::A2dpStatus) {
        takeState(event.number);
    }
}

// uses-cert: stamp GOLD 7F8F-CDB5-0C9F-E7C8
void A2dpTracker::onAudioAnswer(BtAnswerOutcome outcome) noexcept
{
    if (request_ != AudioRequest::Pending) {
        return;
    }
    request_ = outcome == BtAnswerOutcome::Ok ? AudioRequest::Accepted
                                              : AudioRequest::Refused;
}

// uses-cert: stamp GOLD 2F2D-F0DE-F04C-1C38
void A2dpTracker::forgetModule() noexcept
{
    state_ = A2dpState::Unknown;
    request_ = AudioRequest::None;
    stream_.forgetModule();
}

// uses-cert: stamp GOLD C023-5411-9551-1A4C
void A2dpTracker::forgetFormat() noexcept { stream_.forgetFormat(); }

// uses-cert: stamp GOLD 3C26-61BD-E427-3BF5
void A2dpTracker::requestAudio() noexcept
{
    request_ = AudioRequest::Pending;
}

// uses-cert: stamp GOLD 5E0B-55E6-8696-87A5
A2dpState A2dpTracker::state() const noexcept { return state_; }

// uses-cert: stamp GOLD CFE0-C311-9285-E6BA
AudioRequest A2dpTracker::audioRequest() const noexcept
{
    return request_;
}

// uses-cert: stamp GOLD 5091-8E04-6FFF-23EC
void A2dpTracker::seeDspClock(DspClock clock) noexcept
{
    stream_.seeDspClock(clock);
}

// uses-cert: stamp GOLD AAF3-4711-9AB4-D9BA
const BtStreamFormat& A2dpTracker::format() const noexcept
{
    return stream_.report().format;
}

// uses-cert: stamp GOLD 0B2D-7188-95FC-0549
const boot::BtStreamReport& A2dpTracker::stream() const noexcept
{
    return stream_.report();
}

// uses-cert: stamp GOLD 93AC-0602-B769-6CB5
bool A2dpTracker::canStartAudio() const noexcept
{
    return state_ == A2dpState::Connected || state_ == A2dpState::Paused;
}

// uses-cert: stamp GOLD 7066-456D-0A4F-B6E7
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
