// uses-cert: stamp-file GOLD 4FB0-A5E2-0F7A-CAC2
/// @file
/// Asks for the audio again.

#include "bt1058/bt_audio_kick.hpp"

#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 73B0-62F3-09D8-CA86
void BtAudioKick::tick(core::Instant<core::ms> now,
                       A2dpState state) noexcept
{
    if (state == A2dpState::Connected) {
        since_ = since_.value_or(now);
        return;
    }
    since_.reset();
    if (state != A2dpState::Streaming && state != A2dpState::Paused) {
        kicks_ = 0;
    }
}

// uses-cert: stamp GOLD 5900-F2A2-9638-F70D
std::optional<BtJobLine> BtAudioKick::nextLine(
    core::Instant<core::ms> now) const noexcept
{
    const auto period = core::Delay<core::ms>{kBtAudioKickPeriodMs};
    if (!since_ || kicks_ >= kBtAudioKicks || now - *since_ < period) {
        return std::nullopt;
    }
    return BtJobLine{kAtStartAudio};
}

// uses-cert: stamp GOLD 0D44-713E-AE78-3CF6
void BtAudioKick::markSent(core::Instant<core::ms> now) noexcept
{
    ++kicks_;
    since_ = now;
}

}  // namespace bt1058
