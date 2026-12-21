// uses-cert: stamp-file GOLD E5C3-9038-D42B-53EE
/// @file
/// The mute of the audio output.

#include "svc/output_gate.hpp"

namespace svc {

// uses-cert: stamp GOLD 7B7A-87D0-029B-591D
std::expected<void, SourceError> OutputGate::close()
{
    sound_ = OutputSound::MaybeMuted;
    return mute_.mute();
}

// uses-cert: stamp GOLD 3620-60FF-1C01-9C53
std::expected<void, SourceError> OutputGate::open()
{
    const auto unmuted = mute_.unmute();
    if (!unmuted) {
        return std::unexpected(SourceError::UnmuteFailed);
    }
    sound_ = OutputSound::Audible;
    return {};
}

// uses-cert: stamp GOLD 6D3F-E386-0AD4-D24C
std::expected<void, SourceError> OutputGate::openIfLeftMuted()
{
    if (sound_ == OutputSound::Audible) {
        return {};
    }
    return open();
}

}  // namespace svc
