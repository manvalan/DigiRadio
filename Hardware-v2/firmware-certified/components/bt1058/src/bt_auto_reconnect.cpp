// uses-cert: stamp-file GOLD B303-D128-380F-0196
/// @file
/// The radio goes back to its speaker by itself.

#include "bt1058/bt_auto_reconnect.hpp"

#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

namespace {

/// Whether there is nothing to connect: the user wants no connection, or a
/// speaker is connected already.
// uses-cert: stamp GOLD 9D1A-3CDC-D9EF-699D
bool isHeld(const BtJobBoard& board, const BtLinkStateCell& link)
{
    const A2dpState state = link.a2dp();
    return board.userStop() == UserStop::Asked ||
           state == A2dpState::Connected || state == A2dpState::Streaming ||
           state == A2dpState::Paused;
}

}  // namespace

// uses-cert: stamp GOLD 739B-A0B6-4642-AE5E
BtAutoReconnect::BtAutoReconnect(BtJobBoard& board,
                                 const IBtLastSpeaker& store,
                                 const boot::BtStatusCell& status,
                                 const BtLinkStateCell& link) noexcept
    : board_(board), store_(store), status_(status), link_(link)
{
}

// uses-cert: stamp GOLD BD63-F5B6-275B-8114
void BtAutoReconnect::tick(core::Instant<core::ms> now)
{
    if (status_.get() == boot::BtStatus::AnalogOff) {
        rearm();
    } else if (job_) {
        conclude(now);
    } else if (status_.get() == boot::BtStatus::Ready) {
        tryIfDue(now);
    } else {
        due_.reset();
    }
}

// uses-cert: stamp GOLD 7CA2-B8D1-FBB8-96C8
void BtAutoReconnect::rearm()
{
    job_.reset();
    due_.reset();
    tries_ = 0;
    board_.rearm();
}

// uses-cert: stamp GOLD A0B6-08C8-23DB-859C
void BtAutoReconnect::conclude(core::Instant<core::ms> now)
{
    const auto end = board_.collect(*job_);
    if (!end) {
        return;
    }
    job_.reset();
    due_.reset();
    if (end->has_value()) {
        tries_ = kBtAutoWaitsMs.size();
    } else if (end->error() != BtJobFailure::Aborted) {
        ++tries_;
    }
    // The next wait runs from the end of this try.
    tryIfDue(now);
}

// uses-cert: stamp GOLD 80CC-6F29-6729-A62A
void BtAutoReconnect::tryIfDue(core::Instant<core::ms> now)
{
    if (tries_ >= kBtAutoWaitsMs.size()) {
        return;
    }
    if (!due_) {
        due_ = now + core::Delay<core::ms>{kBtAutoWaitsMs[tries_]};
    } else if (now >= *due_ && !isHeld(board_, link_)) {
        submit();
    }
}

// uses-cert: stamp GOLD 7723-F18C-6DF0-87B5
void BtAutoReconnect::submit()
{
    const auto address = store_.address();
    if (!address) {
        tries_ = kBtAutoWaitsMs.size();
        return;
    }
    BtJobReceipt receipt = std::unexpected(BtJobFailure::Busy);
    board_.submit(BtConnectOrder{*address,
                                 core::Delay<core::ms>{kBtAutoBudgetMs}},
                  BtJobOrigin::Auto, receipt);
    if (receipt) {
        job_ = *receipt;
    }
}

}  // namespace bt1058
