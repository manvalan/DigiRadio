// uses-cert: stamp-file GOLD A11A-CE30-7E52-A14B
/// @file
/// Hand over of one bridge request from the network task to the DSP task.

#include "dsp/bridge_exchange.hpp"

#include <utility>

namespace dsp {

// uses-cert: stamp GOLD 0A86-852E-916D-D028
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

// uses-cert: stamp GOLD 9DF9-E370-7F52-6795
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

// uses-cert: stamp GOLD 50FC-4CDD-3C0D-2644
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

// uses-cert: stamp GOLD 35E3-F213-F4B9-D248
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
// uses-cert: stamp GOLD 6238-D346-4ED1-EF94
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
