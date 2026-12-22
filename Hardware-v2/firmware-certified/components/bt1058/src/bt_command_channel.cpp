// uses-cert: stamp-file GOLD 0B4E-4C3E-0970-EA02
/// @file
/// Channel of the AT commands of the BT1058.

#include "bt1058/bt_command_channel.hpp"

#include <cstdint>
#include <optional>

#include "bt1058/bt_channel_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 423B-7C06-0069-8AC7
void BtCommandChannel::submit(BtCommandOwner owner,
                              core::Instant<core::ms> now) noexcept
{
    if (!isIdle()) {
        ++rejected_;
        return;
    }
    inFlight_ = InFlight{owner, now};
}

// uses-cert: stamp GOLD 94CC-86AB-3601-36E4
void BtCommandChannel::onEvent(const BtEvent& event) noexcept
{
    if (event.kind != BtEventKind::Ok && event.kind != BtEventKind::Error) {
        return;
    }
    if (isIdle()) {
        ++unexpected_;
        return;
    }
    finish(event.kind == BtEventKind::Ok ? BtAnswerOutcome::Ok
                                         : BtAnswerOutcome::Error);
}

// uses-cert: stamp GOLD A376-3AB1-5339-B446
void BtCommandChannel::tick(core::Instant<core::ms> now) noexcept
{
    if (!isIdle() &&
        now - inFlight_->sent >= core::Delay<core::ms>{kBtCommandTimeoutMs}) {
        finish(BtAnswerOutcome::TimedOut);
    }
}

// uses-cert: stamp GOLD 5A03-8D99-6466-A175
void BtCommandChannel::consumeAnswer() noexcept { answer_.reset(); }

// uses-cert: stamp GOLD 19A6-CFE4-EE8A-63C0
void BtCommandChannel::reset() noexcept
{
    inFlight_.reset();
    answer_.reset();
}

// uses-cert: stamp GOLD 7E01-C608-8BA1-8D3C
std::optional<BtCommandAnswer> BtCommandChannel::answer() const noexcept
{
    return answer_;
}

// uses-cert: stamp GOLD 6BB3-D0F1-6E42-00D4
bool BtCommandChannel::isIdle() const noexcept
{
    return !inFlight_.has_value();
}

// uses-cert: stamp GOLD 2F30-8DC4-532A-4277
std::uint32_t BtCommandChannel::rejected() const noexcept
{
    return rejected_;
}

// uses-cert: stamp GOLD 9FB9-96A3-2EB9-C71C
std::uint32_t BtCommandChannel::unexpected() const noexcept
{
    return unexpected_;
}

// uses-cert: stamp GOLD AF04-23EB-A623-D643
void BtCommandChannel::finish(BtAnswerOutcome outcome) noexcept
{
    answer_ = BtCommandAnswer{inFlight_->owner, outcome};
    inFlight_.reset();
}

}  // namespace bt1058
