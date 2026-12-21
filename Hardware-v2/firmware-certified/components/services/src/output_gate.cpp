// uses-cert: stamp-file GOLD 6E37-D031-61AC-02B6
/// @file
/// The mute of the audio output.

#include "svc/output_gate.hpp"

namespace svc {

// uses-cert: stamp GOLD B229-AB70-B082-DC99
std::expected<void, SourceError> OutputGate::close()
{
    if (!inStandby()) {
        sound_ = OutputSound::MaybeMuted;
    }
    return mute_.mute();
}

// uses-cert: stamp GOLD E48D-A999-A1AA-A99E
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

// uses-cert: stamp GOLD 162D-7F3D-E926-B993
std::expected<void, SourceError> OutputGate::openIfLeftMuted()
{
    if (sound_ != OutputSound::MaybeMuted) {
        return {};
    }
    return open();
}

// uses-cert: stamp GOLD EB46-4F2F-E018-E056
void OutputGate::forgetStandby() noexcept
{
    if (inStandby()) {
        sound_ = OutputSound::Audible;
    }
}

}  // namespace svc
