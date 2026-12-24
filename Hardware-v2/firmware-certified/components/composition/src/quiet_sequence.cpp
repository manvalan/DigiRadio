// uses-cert: stamp-file GOLD 71D4-C996-E91B-A022
/// @file
/// Mute, wait on the tick, switch off.
#include "composition/quiet_sequence.hpp"

#include <utility>

#include "power/listening_constants.hpp"
#include "svc/source_constants.hpp"

namespace composition {

static_assert(power::kQuietSettle >= svc::kSourceMuteSettle,
              "the supplies must outlast the slew of the mute");

// uses-cert: stamp GOLD 6F01-F6B5-092C-595A
QuietSequence::QuietSequence(const QuietPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 7079-5572-D859-C027
void QuietSequence::begin(
    const OffRequest& request, core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    const bool idle = request.cause == power::OffCause::Idle;
    if (idle && (muting_ || request.seen != plays_.load())) {
        return;
    }
    if (muting_) {
        muting_->request = request;
        return;
    }
    muting_ = Muting{request, now};
    silence();
}

// uses-cert: stamp GOLD 4788-F4C9-5B79-3D42
void QuietSequence::tick(core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    if (!muting_ || now - muting_->since < power::kQuietSettle) {
        return;
    }
    const OffRequest request = muting_->request;
    muting_.reset();
    // The next power-on forgets the standby: nothing to reopen.
    hold_ = Hold::None;
    cut(request, now);
}

// uses-cert: stamp GOLD 3AF7-E1AB-34FC-FE59
void QuietSequence::playAsked()
{
    const std::lock_guard held{mutex_};
    plays_ = PlayCount{std::to_underlying(plays_.load()) + 1};
    muting_.reset();
    if (std::exchange(hold_, Hold::None) == Hold::Ours) {
        // A failed reopening is retried by the source sync.
        static_cast<void>(ports_.output.leave());
    }
}

// uses-cert: stamp GOLD 4EC0-A7B4-0AB9-370E
void QuietSequence::note(power::OffCause cause) noexcept
{
    lastOff_ = cause;
}

// uses-cert: stamp GOLD 383E-CE3A-ADC0-A35C
bool QuietSequence::stopping() const
{
    const std::lock_guard held{mutex_};
    return muting_.has_value();
}

// uses-cert: stamp GOLD 0436-B056-EBD3-B92A
power::OffCause QuietSequence::lastOff() const noexcept
{
    return lastOff_;
}

// uses-cert: stamp GOLD D446-75CF-74EF-ADD1
PlayCount QuietSequence::plays() const noexcept
{
    return plays_;
}

// uses-cert: stamp GOLD 05E4-1173-AE1C-0087
void QuietSequence::silence()
{
    // A standby already held is someone else's: it is not ours to reopen.
    if (ports_.output.held()) {
        return;
    }
    hold_ = ports_.output.enter() ? Hold::Ours : Hold::None;
}

// uses-cert: stamp GOLD FD83-AB57-DC8A-EDFB
void QuietSequence::cut(
    const OffRequest& request, core::Instant<core::ms> now)
{
    // The supplies are cut even when a pin fails: the cause holds. A sleep
    // is the choice of a person: the preference goes to Off.
    const bool asked = request.cause == power::OffCause::Person ||
        request.cause == power::OffCause::Sleep;
    if (asked) {
        static_cast<void>(ports_.dispatcher.handleAnalog(
            commands::CommandId::AnalogOff, request.channel, ports_.control,
            now));
    } else if (ports_.control.state(now).state != power::AnalogState::Off) {
        static_cast<void>(
            ports_.dispatcher.cutAnalogForIdle(ports_.control));
    } else {
        return;
    }
    note(request.cause);
}

}  // namespace composition
