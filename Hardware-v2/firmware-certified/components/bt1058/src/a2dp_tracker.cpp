// uses-cert: stamp-file GOLD 156E-53C9-8480-316B
/// @file
/// A2DP state of the BT1058.

#include "bt1058/a2dp_tracker.hpp"

#include <array>
#include <cstdint>

namespace bt1058 {

// uses-cert: stamp GOLD 1964-50B9-8D16-DB90
void A2dpTracker::onEvent(const BtEvent& event) noexcept
{
    stream_.onEvent(event);
    if (event.kind == BtEventKind::A2dpStatus) {
        takeState(event.number);
    }
}

// uses-cert: stamp GOLD BA88-D0E3-78B8-45D1
void A2dpTracker::onAudioAnswer(BtAnswerOutcome outcome) noexcept
{
    if (request_ != AudioRequest::Pending) {
        return;
    }
    request_ = outcome == BtAnswerOutcome::Ok ? AudioRequest::Accepted
                                              : AudioRequest::Refused;
}

// uses-cert: stamp GOLD 6CD1-DC9F-3753-A7E1
void A2dpTracker::forgetModule() noexcept
{
    state_ = A2dpState::Unknown;
    request_ = AudioRequest::None;
    stream_.forgetModule();
}

// uses-cert: stamp GOLD 79A3-8ABE-9706-E49B
void A2dpTracker::requestAudio() noexcept
{
    request_ = AudioRequest::Pending;
}

// uses-cert: stamp GOLD 00CF-AF71-8D0D-82F0
A2dpState A2dpTracker::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 25C7-B93E-2658-6B11
AudioRequest A2dpTracker::audioRequest() const noexcept
{
    return request_;
}

// uses-cert: stamp GOLD A680-BDDD-E5AE-CD8D
void A2dpTracker::seeDspClock(DspClock clock) noexcept
{
    stream_.seeDspClock(clock);
}

// uses-cert: stamp GOLD 4C9B-9E8A-5594-7332
const BtStreamFormat& A2dpTracker::format() const noexcept
{
    return stream_.report().format;
}

// uses-cert: stamp GOLD 4C23-C544-C860-EFE6
const boot::BtStreamReport& A2dpTracker::stream() const noexcept
{
    return stream_.report();
}

// uses-cert: stamp GOLD C314-1CC6-9191-88AD
bool A2dpTracker::canStartAudio() const noexcept
{
    return state_ == A2dpState::Connected || state_ == A2dpState::Paused;
}

// uses-cert: stamp GOLD 6044-5004-F1EE-F283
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
