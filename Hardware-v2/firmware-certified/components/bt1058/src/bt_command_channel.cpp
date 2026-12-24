// uses-cert: stamp-file GOLD C770-6B60-2FBE-0C9D
/// @file
/// Channel of the AT commands of the BT1058.

#include "bt1058/bt_command_channel.hpp"

#include <cstdint>
#include <optional>

#include "bt1058/bt_channel_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 8E5F-D18C-4B7E-6477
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

// uses-cert: stamp GOLD E280-7DDA-4DF5-4D7A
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

// uses-cert: stamp GOLD D114-94CC-23CA-AB42
void BtCommandChannel::tick(core::Instant<core::ms> now) noexcept
{
    if (!isIdle() && now - inFlight_->sent >= inFlight_->budget) {
        finish(BtAnswerOutcome::TimedOut);
    }
}

// uses-cert: stamp GOLD 8029-11DD-A0CC-C001
void BtCommandChannel::consumeAnswer() noexcept { answer_.reset(); }

// uses-cert: stamp GOLD E549-5684-98C8-722F
void BtCommandChannel::reset() noexcept
{
    inFlight_.reset();
    answer_.reset();
}

// uses-cert: stamp GOLD 5B95-4E62-6ECE-524B
std::optional<BtCommandAnswer> BtCommandChannel::answer() const noexcept
{
    return answer_;
}

// uses-cert: stamp GOLD BF25-2A91-C34F-D72B
bool BtCommandChannel::isIdle() const noexcept
{
    return !inFlight_.has_value();
}

// uses-cert: stamp GOLD 7B20-5752-AF7C-92AE
std::uint32_t BtCommandChannel::rejected() const noexcept
{
    return rejected_;
}

// uses-cert: stamp GOLD 09D9-C1AA-3947-7827
std::uint32_t BtCommandChannel::unexpected() const noexcept
{
    return unexpected_;
}

// uses-cert: stamp GOLD 033A-0CCB-C8C0-A57B
void BtCommandChannel::finish(BtAnswerOutcome outcome) noexcept
{
    answer_ = BtCommandAnswer{inFlight_->owner, outcome};
    inFlight_.reset();
}

}  // namespace bt1058
