// uses-cert: stamp-file GOLD 648D-1915-9664-8766
/// @file
/// Mute, wait on the tick, switch off.
#include "composition/quiet_sequence.hpp"

#include <utility>

#include "power/listening_constants.hpp"
#include "svc/source_constants.hpp"

namespace composition {

static_assert(power::kQuietSettle >= svc::kSourceMuteSettle,
              "the supplies must outlast the slew of the mute");

// uses-cert: stamp GOLD 6856-D889-5707-D98E
QuietSequence::QuietSequence(const QuietPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 5FEF-7B80-922E-024C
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

// uses-cert: stamp GOLD 0759-126A-6281-7E21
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

// uses-cert: stamp GOLD DD40-25A2-4B83-6BDC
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

// uses-cert: stamp GOLD CAA7-A178-D2A1-FE2E
void QuietSequence::note(power::OffCause cause) noexcept
{
    OffNote before = lastOff_.load();
    OffNote after{cause, {}};
    do {
        after.count = OffCount{static_cast<std::uint16_t>(
            std::to_underlying(before.count) + 1)};
    } while (!lastOff_.compare_exchange_weak(before, after));
}

// uses-cert: stamp GOLD 4FC6-C8A3-FDA2-F86F
bool QuietSequence::stopping() const
{
    const std::lock_guard held{mutex_};
    return muting_.has_value();
}

// uses-cert: stamp GOLD 9AA9-3B71-4B5F-0772
power::OffCause QuietSequence::lastOff() const noexcept
{
    return lastOff_.load().cause;
}

// uses-cert: stamp GOLD A1DC-E3CA-6F65-615B
OffCount QuietSequence::offs() const noexcept
{
    return lastOff_.load().count;
}

// uses-cert: stamp GOLD E8BF-17A5-B63E-8E40
PlayCount QuietSequence::plays() const noexcept
{
    return plays_;
}

// uses-cert: stamp GOLD E921-3170-C4F4-78C9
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

// uses-cert: stamp GOLD 83EF-7E41-8377-74DC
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

// uses-cert: stamp GOLD 21CB-C263-3DF8-BE5E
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
