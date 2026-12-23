// uses-cert: stamp-file GOLD BF57-8FF8-C1DD-EA78
/// @file
/// Channel of the AT commands of the BT1058.

#include "bt1058/bt_command_channel.hpp"

#include <cstdint>
#include <optional>

#include "bt1058/bt_channel_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 01BD-CEB0-BF8F-5D19
void BtCommandChannel::submit(BtCommandOwner owner,
                              core::Instant<core::ms> now,
                              core::Delay<core::ms> budget) noexcept
{
    if (!isIdle()) {
        ++rejected_;
        return;
    }
    inFlight_ = InFlight{owner, now, budget};
}

// uses-cert: stamp GOLD 96C0-9414-D3E2-08FA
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

// uses-cert: stamp GOLD D57A-F8BA-18A1-E73C
void BtCommandChannel::tick(core::Instant<core::ms> now) noexcept
{
    if (!isIdle() && now - inFlight_->sent >= inFlight_->budget) {
        finish(BtAnswerOutcome::TimedOut);
    }
}

// uses-cert: stamp GOLD 5BA1-166B-9887-2D2A
void BtCommandChannel::consumeAnswer() noexcept { answer_.reset(); }

// uses-cert: stamp GOLD 8C8F-F456-E7B8-717D
void BtCommandChannel::reset() noexcept
{
    inFlight_.reset();
    answer_.reset();
}

// uses-cert: stamp GOLD 7DF9-2D70-4190-E774
std::optional<BtCommandAnswer> BtCommandChannel::answer() const noexcept
{
    return answer_;
}

// uses-cert: stamp GOLD DE3A-8459-15D2-D014
bool BtCommandChannel::isIdle() const noexcept
{
    return !inFlight_.has_value();
}

// uses-cert: stamp GOLD B1D3-A419-61B7-9980
std::uint32_t BtCommandChannel::rejected() const noexcept
{
    return rejected_;
}

// uses-cert: stamp GOLD B350-EBAF-B117-1ABD
std::uint32_t BtCommandChannel::unexpected() const noexcept
{
    return unexpected_;
}

// uses-cert: stamp GOLD A828-A474-3A21-ACE1
void BtCommandChannel::finish(BtAnswerOutcome outcome) noexcept
{
    answer_ = BtCommandAnswer{inFlight_->owner, outcome};
    inFlight_.reset();
}

}  // namespace bt1058
