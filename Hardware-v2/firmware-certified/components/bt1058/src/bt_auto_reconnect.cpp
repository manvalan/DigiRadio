// uses-cert: stamp-file GOLD 94A9-FE33-6988-BBAB
/// @file
/// The radio goes back to its speaker by itself.

#include "bt1058/bt_auto_reconnect.hpp"

#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

namespace {

/// Whether there is nothing to connect: the user wants no connection, or a
/// speaker is connected already.
// uses-cert: stamp GOLD BC27-CFC2-7E1B-A445
bool isHeld(const BtJobBoard& board, const BtLinkStateCell& link)
{
    const A2dpState state = link.a2dp();
    return board.userStop() == UserStop::Asked ||
           state == A2dpState::Connected || state == A2dpState::Streaming ||
           state == A2dpState::Paused;
}

}  // namespace

// uses-cert: stamp GOLD 8B6D-7F78-C064-3D67
BtAutoReconnect::BtAutoReconnect(BtJobBoard& board,
                                 const IBtLastSpeaker& store,
                                 const boot::BtStatusCell& status,
                                 const BtLinkStateCell& link) noexcept
    : board_(board), store_(store), status_(status), link_(link)
{
}

// uses-cert: stamp GOLD 917A-886C-8775-8271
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

// uses-cert: stamp GOLD 3D18-5DA1-CA34-608D
void BtAutoReconnect::rearm()
{
    job_.reset();
    due_.reset();
    tries_ = 0;
    board_.rearm();
}

// uses-cert: stamp GOLD 15E7-EE7D-8B84-B301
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

// uses-cert: stamp GOLD 3A47-4E26-3BB6-D949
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

// uses-cert: stamp GOLD E943-EDC7-DF8E-324A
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
