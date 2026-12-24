// uses-cert: stamp-file GOLD 69C2-5F0F-545F-4C4C
/// @file
/// Mute, wait on the tick, switch off.
#include "composition/quiet_sequence.hpp"

#include <utility>

#include "power/listening_constants.hpp"
#include "svc/source_constants.hpp"

namespace composition {

static_assert(power::kQuietSettle >= svc::kSourceMuteSettle,
              "the supplies must outlast the slew of the mute");

// uses-cert: stamp GOLD 3A9D-47BC-EB17-7EAD
QuietSequence::QuietSequence(const QuietPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 1B11-26D5-B4F5-D722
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

// uses-cert: stamp GOLD BFC1-8E30-9372-DAA1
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

// uses-cert: stamp GOLD 94FF-18F8-90A0-E843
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

// uses-cert: stamp GOLD 200F-1892-3ABF-CCBF
void QuietSequence::note(power::OffCause cause) noexcept
{
    lastOff_ = cause;
}

// uses-cert: stamp GOLD 2671-BB0F-F9F0-42B4
bool QuietSequence::stopping() const
{
    const std::lock_guard held{mutex_};
    return muting_.has_value();
}

// uses-cert: stamp GOLD BC9B-F568-D6ED-DB72
power::OffCause QuietSequence::lastOff() const noexcept
{
    return lastOff_;
}

// uses-cert: stamp GOLD 0754-7A41-4CB1-F110
PlayCount QuietSequence::plays() const noexcept
{
    return plays_;
}

// uses-cert: stamp GOLD 6160-751C-14EF-3D19
void QuietSequence::silence()
{
    // A standby already held is someone else's: it is not ours to reopen.
    if (ports_.output.held()) {
        return;
    }
    hold_ = ports_.output.enter() ? Hold::Ours : Hold::None;
}

// uses-cert: stamp GOLD F0D1-88FF-4BE9-C694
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
