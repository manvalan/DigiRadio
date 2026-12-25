// uses-cert: stamp-file GOLD 6DF7-D2F6-1477-0E89
/// @file
/// Mute, wait on the tick, switch off.
#include "composition/quiet_sequence.hpp"

#include <utility>

#include "power/listening_constants.hpp"
#include "svc/source_constants.hpp"

namespace composition {

static_assert(power::kQuietSettle >= svc::kSourceMuteSettle,
              "the supplies must outlast the slew of the mute");

// uses-cert: stamp GOLD FA21-E735-FCE3-60FD
QuietSequence::QuietSequence(const QuietPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 58E0-FAEC-25E0-AE71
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

// uses-cert: stamp GOLD 5600-7463-2675-0B52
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
    // The supplies are off: there is nothing left to open.
    ports_.stopping.release();
}

// uses-cert: stamp GOLD 1053-E539-D5C2-B005
void QuietSequence::playAsked()
{
    const std::lock_guard held{mutex_};
    plays_ = PlayCount{std::to_underlying(plays_.load()) + 1};
    muting_.reset();
    // Who closed reopens: released first, or the reopening is refused.
    ports_.stopping.release();
    if (std::exchange(hold_, Hold::None) == Hold::Ours) {
        // A failed reopening is retried by the source sync.
        static_cast<void>(ports_.output.leave());
    }
}

// uses-cert: stamp GOLD 241A-3B4E-CC45-CDE7
void QuietSequence::note(power::OffCause cause) noexcept
{
    lastOff_ = cause;
}

// uses-cert: stamp GOLD C4FB-324A-6E0F-D158
bool QuietSequence::stopping() const
{
    const std::lock_guard held{mutex_};
    return muting_.has_value();
}

// uses-cert: stamp GOLD 6D8B-2236-3B1A-3112
power::OffCause QuietSequence::lastOff() const noexcept
{
    return lastOff_;
}

// uses-cert: stamp GOLD 537D-459A-BF23-7813
PlayCount QuietSequence::plays() const noexcept
{
    return plays_;
}

// uses-cert: stamp GOLD 1CB1-E805-982A-96FA
void QuietSequence::silence()
{
    // Held first: from here on nothing opens the sound.
    ports_.stopping.hold();
    // A standby already held is someone else's: it is not ours to reopen.
    if (ports_.output.held()) {
        return;
    }
    hold_ = ports_.output.enter() ? Hold::Ours : Hold::None;
}

// uses-cert: stamp GOLD BF33-4BE1-9AFF-46CC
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
