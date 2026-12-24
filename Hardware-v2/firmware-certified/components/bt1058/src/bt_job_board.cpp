// uses-cert: stamp-file GOLD D58B-CA7C-9ADC-902A
/// @file
/// Where the tasks that ask for an order and the module task meet.

#include "bt1058/bt_job_board.hpp"

#include <utility>
#include <variant>

namespace bt1058 {

namespace {

/// What the status calls an order.
// uses-cert: stamp GOLD E841-AAE8-67D8-E4DC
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
// uses-cert: stamp GOLD E55A-B2DE-5D9E-23E9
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

// uses-cert: stamp GOLD 98B4-F677-6144-0655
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

// uses-cert: stamp GOLD 05AB-005F-F725-FE2B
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

// uses-cert: stamp GOLD 99E8-1657-F84F-6C3A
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

// uses-cert: stamp GOLD DAD6-FA64-809E-95BE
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

// uses-cert: stamp GOLD 5D2E-2EDE-589E-8005
UserStop BtJobBoard::userStop() const
{
    const std::lock_guard guard(lock_);
    return userStop_;
}

// uses-cert: stamp GOLD 47C1-0719-318F-1F22
void BtJobBoard::rearm()
{
    const std::lock_guard guard(lock_);
    userStop_ = UserStop::None;
}

// uses-cert: stamp GOLD 4B52-05D9-7B76-46D8
BtJobActivity BtJobBoard::activity() const
{
    const std::lock_guard guard(lock_);
    const auto& ticket = pending_ ? pending_ : running_;
    return ticket ? activityOf(ticket->order) : BtJobActivity::None;
}

// uses-cert: stamp GOLD F451-3F98-223C-2823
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

// uses-cert: stamp GOLD B90F-F39D-07AA-CB3A
bool BtJobBoard::refuses(BtJobOrigin origin) const
{
    if (origin == BtJobOrigin::Auto) {
        return pending_ || running_;
    }
    return (pending_ && pending_->origin == BtJobOrigin::User) ||
           (running_ && running_->origin == BtJobOrigin::User);
}

// uses-cert: stamp GOLD 2F19-5C15-7388-ED24
void BtJobBoard::settle(const Ticket& ticket, const BtJobReport& report)
{
    done_[static_cast<std::size_t>(std::to_underlying(ticket.origin))] =
        Done{ticket.id, report};
}

// uses-cert: stamp GOLD 1B48-3B72-55C5-D878
void BtJobBoard::harvest(BtSpeakerJob& job)
{
    if (running_ && job.report()) {
        settle(*running_, *job.report());
        running_.reset();
        job.consumeReport();
    }
}

// uses-cert: stamp GOLD 4593-9AE5-BDA4-1040
void BtJobBoard::startPending(BtSpeakerJob& job)
{
    if (pending_ && !running_) {
        job.start(pending_->order);
        running_ = std::move(pending_);
        pending_.reset();
    }
}

}  // namespace bt1058
