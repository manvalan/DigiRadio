// uses-cert: stamp-file GOLD E3E0-C5C1-A927-FAF4
/// @file
/// The mute of the audio output.

#include "svc/output_gate.hpp"

namespace svc {

namespace {

/// What the caller is told of an unmute that did not go: a held sound and
/// a missing supply keep their name, any other cause is a failed unmute.
// uses-cert: stamp GOLD 346E-6A55-C7E4-0573
SourceError refusalOf(SourceError cause) noexcept
{
    return isHeld(cause) || cause == SourceError::AnalogOff
               ? cause
               : SourceError::UnmuteFailed;
}

}  // namespace

// uses-cert: stamp GOLD 4E84-5C70-7F69-8033
std::expected<void, SourceError> OutputGate::close()
{
    if (!inStandby()) {
        sound_ = OutputSound::MaybeMuted;
    }
    return mute_.mute();
}

// uses-cert: stamp GOLD C0CE-654C-7470-A96E
std::expected<void, SourceError> OutputGate::open()
{
    if (inStandby()) {
        return {};
    }
    return unmuteAndNote();
}

// uses-cert: stamp GOLD 959E-9B6D-94AD-C1EF
std::expected<void, SourceError> OutputGate::leaveStandby()
{
    const auto opened = unmuteAndNote();
    // A held sound keeps the standby: nothing reopens behind it. A driver
    // that failed ends it, and the sync asks the unmute again.
    if (!opened && !isHeld(opened.error())) {
        sound_ = OutputSound::MaybeMuted;
    }
    return opened;
}

// uses-cert: stamp GOLD BE9A-4503-4B40-765D
std::expected<void, SourceError> OutputGate::unmuteAndNote()
{
    const auto unmuted = mute_.unmute();
    if (!unmuted) {
        return std::unexpected(refusalOf(unmuted.error()));
    }
    sound_ = OutputSound::Audible;
    return {};
}

// uses-cert: stamp GOLD A639-E53A-8B86-431D
std::expected<void, SourceError> OutputGate::openIfLeftMuted()
{
    if (sound_ != OutputSound::MaybeMuted) {
        return {};
    }
    return open();
}

// uses-cert: stamp GOLD E65C-431B-8874-3858
void OutputGate::forgetStandby() noexcept
{
    if (inStandby()) {
        sound_ = OutputSound::Audible;
    }
}

}  // namespace svc
