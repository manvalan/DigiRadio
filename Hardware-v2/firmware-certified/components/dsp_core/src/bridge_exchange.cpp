// uses-cert: stamp-file GOLD 4EDF-B9AA-F6E8-E833
/// @file
/// Hand over of one bridge request from the network task to the DSP task.

#include "dsp/bridge_exchange.hpp"

#include <utility>

namespace dsp {

// uses-cert: stamp GOLD 7D12-4BE0-76CB-EA0D
std::expected<BridgeReply, DspError> BridgeExchange::exchange(
    SigmaRequest request, std::chrono::milliseconds timeout)
{
    std::unique_lock<std::mutex> lock(mutex_);
    if (slot_.stage != Stage::Empty) {
        return std::unexpected(DspError::Busy);
    }
    slot_.request = std::move(request);
    slot_.stage = Stage::Queued;
    changed_.notify_all();
    const bool answered = changed_.wait_for(
        lock, timeout, [this] { return slot_.stage == Stage::Answered; });
    if (!answered) {
        return std::unexpected(giveUp(slot_));
    }
    slot_.stage = Stage::Empty;
    return std::move(slot_.reply);
}

// uses-cert: stamp GOLD 68DB-EB9B-1B14-558A
std::optional<SigmaRequest> BridgeExchange::take(
    std::chrono::milliseconds wait)
{
    std::unique_lock<std::mutex> lock(mutex_);
    if (!changed_.wait_for(
            lock, wait, [this] { return slot_.stage == Stage::Queued; })) {
        return std::nullopt;
    }
    slot_.stage = Stage::Taken;
    return std::exchange(slot_.request, std::nullopt);
}

// uses-cert: stamp GOLD B0B2-21E4-5550-4930
void BridgeExchange::complete(BridgeReply reply)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (slot_.stage == Stage::Abandoned) {
        slot_.stage = Stage::Empty;
        return;
    }
    if (slot_.stage != Stage::Taken) {
        return;
    }
    slot_.reply = std::move(reply);
    slot_.stage = Stage::Answered;
    changed_.notify_all();
}

// uses-cert: stamp GOLD B2F6-BF95-5419-3B28
void BridgeExchange::abandon(DspError cause)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (slot_.stage == Stage::Abandoned) {
        slot_.stage = Stage::Empty;
        return;
    }
    if (slot_.stage != Stage::Queued && slot_.stage != Stage::Taken) {
        return;
    }
    slot_.request.reset();
    slot_.reply = BridgeReply{std::unexpected(cause), {}};
    slot_.stage = Stage::Answered;
    changed_.notify_all();
}

/// Cancels a request still queued; a taken one is only marked, for its
/// answer to be dropped. The mutex must be held.
// uses-cert: stamp GOLD 9D33-70AF-23DE-642E
DspError BridgeExchange::giveUp(Slot& slot)
{
    if (slot.stage == Stage::Queued) {
        slot.stage = Stage::Empty;
        slot.request.reset();
        return DspError::Timeout;
    }
    slot.stage = Stage::Abandoned;
    return DspError::OutcomeUnknown;
}

}  // namespace dsp
