// uses-cert: stamp-file GOLD 96BB-11D0-07FF-DFDB
/// @file
/// Channel of the AT commands of the BT1058.

#include "bt1058/bt_command_channel.hpp"

#include <cstdint>
#include <optional>

#include "bt1058/bt_channel_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 7858-CBED-8238-4672
void BtCommandChannel::submit(BtCommandOwner owner,
                              std::uint32_t nowMs) noexcept
{
    if (!isIdle()) {
        ++rejected_;
        return;
    }
    inFlight_ = InFlight{owner, nowMs};
}

// uses-cert: stamp GOLD ECBE-9431-7506-931C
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

// uses-cert: stamp GOLD B9AE-F246-3AC2-6D4E
void BtCommandChannel::tick(std::uint32_t nowMs) noexcept
{
    // The unsigned difference stays right across the wrap of the time.
    if (!isIdle() && nowMs - inFlight_->sentMs >= kBtCommandTimeoutMs) {
        finish(BtAnswerOutcome::TimedOut);
    }
}

// uses-cert: stamp GOLD 1E10-36A7-9A64-B776
void BtCommandChannel::consumeAnswer() noexcept { answer_.reset(); }

// uses-cert: stamp GOLD 95D0-D86B-D0F7-1D18
void BtCommandChannel::reset() noexcept
{
    inFlight_.reset();
    answer_.reset();
}

// uses-cert: stamp GOLD DFDF-43A2-3FD5-3DB3
std::optional<BtCommandAnswer> BtCommandChannel::answer() const noexcept
{
    return answer_;
}

// uses-cert: stamp GOLD 60F9-E179-5938-AED6
bool BtCommandChannel::isIdle() const noexcept
{
    return !inFlight_.has_value();
}

// uses-cert: stamp GOLD A451-62AB-6151-CDE5
std::uint32_t BtCommandChannel::rejected() const noexcept
{
    return rejected_;
}

// uses-cert: stamp GOLD EB6F-2876-D46E-00D5
std::uint32_t BtCommandChannel::unexpected() const noexcept
{
    return unexpected_;
}

// uses-cert: stamp GOLD 1424-6785-0FC8-D68A
void BtCommandChannel::finish(BtAnswerOutcome outcome) noexcept
{
    answer_ = BtCommandAnswer{inFlight_->owner, outcome};
    inFlight_.reset();
}

}  // namespace bt1058
