// uses-cert: stamp-file GOLD EC72-E5D1-2BA8-C4A8
/// @file
/// Asks for the audio again.

#include "bt1058/bt_audio_kick.hpp"

#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 9121-8E90-FDE5-8CC7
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

// uses-cert: stamp GOLD 0008-D9A2-6AA8-ADE8
std::optional<BtJobLine> BtAudioKick::nextLine(
    core::Instant<core::ms> now) const noexcept
{
    const auto period = core::Delay<core::ms>{kBtAudioKickPeriodMs};
    if (!since_ || kicks_ >= kBtAudioKicks || now - *since_ < period) {
        return std::nullopt;
    }
    return BtJobLine{kAtStartAudio};
}

// uses-cert: stamp GOLD E880-EDE6-ED3C-BBDD
void BtAudioKick::markSent(core::Instant<core::ms> now) noexcept
{
    ++kicks_;
    since_ = now;
}

}  // namespace bt1058
