// uses-cert: stamp-file GOLD F9F5-40F1-3D37-4597
/// @file
/// The mute of the audio output.

#include "svc/output_gate.hpp"

namespace svc {

// uses-cert: stamp GOLD F60A-2BFC-2651-F087
std::expected<void, SourceError> OutputGate::close()
{
    if (!inStandby()) {
        sound_ = OutputSound::MaybeMuted;
    }
    return mute_.mute();
}

// uses-cert: stamp GOLD F749-3FA0-F334-1D13
std::expected<void, SourceError> OutputGate::open()
{
    if (inStandby()) {
        return {};
    }
    const auto unmuted = mute_.unmute();
    if (!unmuted) {
        return std::unexpected(SourceError::UnmuteFailed);
    }
    sound_ = OutputSound::Audible;
    return {};
}

// uses-cert: stamp GOLD F884-32CE-12B2-7829
std::expected<void, SourceError> OutputGate::openIfLeftMuted()
{
    if (sound_ != OutputSound::MaybeMuted) {
        return {};
    }
    return open();
}

// uses-cert: stamp GOLD 5744-9F4C-7FA9-6F40
void OutputGate::forgetStandby() noexcept
{
    if (inStandby()) {
        sound_ = OutputSound::Audible;
    }
}

}  // namespace svc
