// uses-cert: stamp-file GOLD 7618-C678-0435-1E58
/// @file
/// Mute, wait on the tick, switch off.
#include "composition/quiet_sequence.hpp"

#include <utility>

#include "power/listening_constants.hpp"
#include "svc/source_constants.hpp"

namespace composition {

static_assert(power::kQuietSettle >= svc::kSourceMuteSettle,
              "the supplies must outlast the slew of the mute");

// uses-cert: stamp GOLD 31DD-DACD-335A-7940
QuietSequence::QuietSequence(const QuietPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD FD2D-653B-A665-E5F6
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

// uses-cert: stamp GOLD 0D2F-8A9F-B91D-98B0
void QuietSequence::tick(core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    if (!muting_) {
        followSupply(now);
        return;
    }
    if (now - muting_->since < power::kQuietSettle) {
        return;
    }
    const OffRequest request = muting_->request;
    muting_.reset();
    cut(request, now);
    // The next power-on forgets the standby: nothing to reopen. One still
    // held kept its supplies, so it is still to be reopened.
    if (!ports_.output.held()) {
        hold_ = Hold::None;
    }
    // Only the standby keeps the sound held from here on.
    ports_.stopping.release();
    followSupply(now);
}

// uses-cert: stamp GOLD 1B05-56B2-744A-CA55
void QuietSequence::playAsked()
{
    const std::lock_guard held{mutex_};
    plays_ = PlayCount{std::to_underlying(plays_.load()) + 1};
    muting_.reset();
    // Who closed reopens: released first, or the reopening is refused.
    ports_.stopping.release();
    ports_.standbyHold.release();
    if (std::exchange(hold_, Hold::None) == Hold::Ours) {
        // A failed reopening is retried by the source sync.
        static_cast<void>(ports_.output.leave());
    }
}

// uses-cert: stamp GOLD E52A-DA27-C2D1-C030
void QuietSequence::note(power::OffCause cause) noexcept
{
    lastOff_ = cause;
}

// uses-cert: stamp GOLD 2422-5CBB-4C75-28E5
bool QuietSequence::stopping() const
{
    const std::lock_guard held{mutex_};
    return muting_.has_value();
}

// uses-cert: stamp GOLD 389D-F06F-4358-CE58
power::OffCause QuietSequence::lastOff() const noexcept
{
    return lastOff_;
}

// uses-cert: stamp GOLD 9D7F-D372-224B-C110
PlayCount QuietSequence::plays() const noexcept
{
    return plays_;
}

// uses-cert: stamp GOLD A427-7029-CB0A-73F8
void QuietSequence::silence()
{
    // Held first: from here on nothing opens the sound.
    ports_.stopping.hold();
    ports_.standbyHold.hold();
    seenOff_ = false;
    // A standby already held is someone else's: it is not ours to reopen.
    if (ports_.output.held()) {
        return;
    }
    hold_ = ports_.output.enter() ? Hold::Ours : Hold::None;
}

// uses-cert: stamp GOLD CFB7-FF2D-F1DF-2CD3
void QuietSequence::followSupply(core::Instant<core::ms> now)
{
    const power::AnalogState domain = ports_.control.state(now).state;
    if (domain == power::AnalogState::Off) {
        seenOff_ = true;
    } else if (domain == power::AnalogState::On && seenOff_) {
        seenOff_ = false;
        ports_.standbyHold.release();
    }
}

// uses-cert: stamp GOLD 7E97-F591-B573-7BE6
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
