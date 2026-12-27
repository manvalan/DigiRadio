// uses-cert: stamp-file GOLD 3605-8BC4-7290-1133
/// @file
/// Mute, wait on the tick, switch off.
#include "composition/quiet_sequence.hpp"

#include <utility>

#include "power/listening_constants.hpp"
#include "svc/source_constants.hpp"

namespace composition {

static_assert(power::kQuietSettle >= svc::kSourceMuteSettle,
              "the supplies must outlast the slew of the mute");

// uses-cert: stamp GOLD BC30-27C8-DC5A-C449
QuietSequence::QuietSequence(const QuietPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD CB2C-B0E0-9736-6976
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

// uses-cert: stamp GOLD EA7E-6905-7699-3DAF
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

// uses-cert: stamp GOLD 5EA4-952E-37C8-6C90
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

// uses-cert: stamp GOLD 35F9-167D-785C-8F73
void QuietSequence::note(power::OffCause cause) noexcept
{
    OffNote before = lastOff_.load();
    OffNote after{cause, {}, {}};
    do {
        after.count = OffCount{static_cast<std::uint16_t>(
            std::to_underlying(before.count) + 1)};
    } while (!lastOff_.compare_exchange_weak(before, after));
}

// uses-cert: stamp GOLD 31D7-2233-22A8-A7AE
bool QuietSequence::stopping() const
{
    const std::lock_guard held{mutex_};
    return muting_.has_value();
}

// uses-cert: stamp GOLD BFE8-A182-E94E-B8D7
power::OffCause QuietSequence::lastOff() const noexcept
{
    return lastOff_.load().cause;
}

// uses-cert: stamp GOLD C740-EE02-041B-5AD9
OffCount QuietSequence::offs() const noexcept
{
    return lastOff_.load().count;
}

// uses-cert: stamp GOLD 05D7-A62D-62D6-1321
PlayCount QuietSequence::plays() const noexcept
{
    return plays_;
}

// uses-cert: stamp GOLD EFFF-3CE3-BE00-0810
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

// uses-cert: stamp GOLD BFCA-7324-0B76-66CB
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

// uses-cert: stamp GOLD F819-0BDE-058A-6A72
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
