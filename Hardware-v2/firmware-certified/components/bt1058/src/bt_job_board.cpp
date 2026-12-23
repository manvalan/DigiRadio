// uses-cert: stamp-file GOLD 02A6-6646-39BB-3171
/// @file
/// Where the tasks that ask for an order and the module task meet.

#include "bt1058/bt_job_board.hpp"

#include <utility>
#include <variant>

namespace bt1058 {

namespace {

/// What the status calls an order.
// uses-cert: stamp GOLD 95D4-5133-2450-F0F8
BtJobActivity activityOf(const BtOrder& order) noexcept
{
    if (std::holds_alternative<BtScanOrder>(order)) {
        return BtJobActivity::Scan;
    }
    if (std::holds_alternative<BtConnectOrder>(order)) {
        return BtJobActivity::Connect;
    }
    return BtJobActivity::None;
}

/// The wish to stay disconnected after an order of the user.
// uses-cert: stamp GOLD 9820-F4E5-F633-5116
UserStop stopAfter(const BtOrder& order, UserStop before) noexcept
{
    if (std::holds_alternative<BtDisconnectOrder>(order)) {
        return UserStop::Asked;
    }
    if (std::holds_alternative<BtConnectOrder>(order)) {
        return UserStop::None;
    }
    return before;
}

}  // namespace

// uses-cert: stamp GOLD 4C2E-23D6-4AE1-2F8A
void BtJobBoard::submit(const BtOrder& order, BtJobOrigin origin,
                        BtJobReceipt& receipt)
{
    const std::lock_guard guard(lock_);
    if (refuses(origin)) {
        receipt = std::unexpected(BtJobFailure::Busy);
        return;
    }
    queue(order, origin);
    receipt = BtJobId{lastId_};
}

// uses-cert: stamp GOLD C259-812A-AC72-15FF
std::optional<BtJobReport> BtJobBoard::collect(BtJobId id) const
{
    const std::lock_guard guard(lock_);
    for (const auto& done : done_) {
        if (done && done->id == id) {
            return done->report;
        }
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD C32E-6771-CFB3-6D46
void BtJobBoard::cancel(BtJobId id)
{
    const std::lock_guard guard(lock_);
    if (pending_ && pending_->id == id) {
        settle(*pending_, std::unexpected(BtJobFailure::Aborted));
        pending_.reset();
    } else if (running_ && running_->id == id) {
        cancel_ = id;
    }
}

// uses-cert: stamp GOLD B7B0-2F77-0DEC-90AB
void BtJobBoard::exchange(BtSpeakerJob& job)
{
    const std::lock_guard guard(lock_);
    harvest(job);
    if (running_ && cancel_ == running_->id) {
        cancel_.reset();
        job.cancel();
        harvest(job);
    }
    startPending(job);
}

// uses-cert: stamp GOLD E492-468B-0ACE-1732
UserStop BtJobBoard::userStop() const
{
    const std::lock_guard guard(lock_);
    return userStop_;
}

// uses-cert: stamp GOLD A3BD-B505-A0E2-7248
void BtJobBoard::rearm()
{
    const std::lock_guard guard(lock_);
    userStop_ = UserStop::None;
}

// uses-cert: stamp GOLD 1698-230B-5F98-8C58
BtJobActivity BtJobBoard::activity() const
{
    const std::lock_guard guard(lock_);
    const auto& ticket = pending_ ? pending_ : running_;
    return ticket ? activityOf(ticket->order) : BtJobActivity::None;
}

// uses-cert: stamp GOLD 8B3A-0983-C1BB-2BF1
void BtJobBoard::queue(const BtOrder& order, BtJobOrigin origin)
{
    if (pending_) {
        settle(*pending_, std::unexpected(BtJobFailure::Aborted));
    }
    if (running_) {
        cancel_ = running_->id;
    }
    pending_ = Ticket{BtJobId{++lastId_}, origin, order};
    if (origin == BtJobOrigin::User) {
        userStop_ = stopAfter(order, userStop_);
    }
}

// uses-cert: stamp GOLD C25C-C9FD-58F5-982B
bool BtJobBoard::refuses(BtJobOrigin origin) const
{
    if (origin == BtJobOrigin::Auto) {
        return pending_ || running_;
    }
    return (pending_ && pending_->origin == BtJobOrigin::User) ||
           (running_ && running_->origin == BtJobOrigin::User);
}

// uses-cert: stamp GOLD 09E0-D161-C71D-EDDB
void BtJobBoard::settle(const Ticket& ticket, const BtJobReport& report)
{
    done_[static_cast<std::size_t>(std::to_underlying(ticket.origin))] =
        Done{ticket.id, report};
}

// uses-cert: stamp GOLD C714-208C-BBAE-52EF
void BtJobBoard::harvest(BtSpeakerJob& job)
{
    if (running_ && job.report()) {
        settle(*running_, *job.report());
        running_.reset();
        job.consumeReport();
    }
}

// uses-cert: stamp GOLD 74FF-96FA-7AB9-C073
void BtJobBoard::startPending(BtSpeakerJob& job)
{
    if (pending_ && !running_) {
        job.start(pending_->order);
        running_ = std::move(pending_);
        pending_.reset();
    }
}

}  // namespace bt1058
