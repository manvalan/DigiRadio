// uses-cert: stamp-file GOLD 7B06-D61B-BB49-DC69
/// @file
/// The one way into the bridge session, safe between tasks.

#include "dsp/bridge_controller.hpp"

#include "dsp/bridge_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 06D4-1EF0-9DA5-A9CF
std::expected<void, BridgeError> BridgeController::open(
    const platform::ExplicitCommand& /*command*/,
    const BridgeOpenRequest& request)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (session_.view().state != BridgeState::Closed) {
        return std::unexpected(BridgeError::AlreadyOpen);
    }
    const auto opened = guardsAllow().and_then([this, &request] {
        return session_.open(request, clock_.now());
    });
    if (opened) {
        u14_.invalidate();
        opened_.notify_all();
    }
    return opened;
}

// uses-cert: stamp GOLD 00F5-07C5-289C-64E8
void BridgeController::close(const platform::ExplicitCommand& /*command*/)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.close(BridgeCloseReason::Command);
}

// uses-cert: stamp GOLD 7707-D4D0-6BC0-75D3
void BridgeController::supervise()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const BridgeConditions conditions{
        guards_.power.analogOn() ? AnalogSupply::On : AnalogSupply::Off,
        guards_.update.inProgress() ? UpdateState::Running
                                    : UpdateState::Idle};
    if (const auto reason = session_.expiry(conditions, clock_.now())) {
        session_.close(*reason);
    }
}

// uses-cert: stamp GOLD 2B5C-F279-0A79-93C2
std::expected<void, BridgeError> BridgeController::connect(
    const Ipv4Address& peer)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return session_.connect(peer);
}

// uses-cert: stamp GOLD B2C9-B9A9-02DA-2084
void BridgeController::disconnect()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.disconnect();
}

// uses-cert: stamp GOLD 2899-DA52-FA41-F1C6
void BridgeController::activity()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.activity(clock_.now());
}

// uses-cert: stamp GOLD 22CA-1A91-0FB7-0F4B
void BridgeController::listenFailed()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.close(BridgeCloseReason::ListenFailed);
}

// uses-cert: stamp GOLD 8C21-A874-B1C2-ECA1
BridgeStatusView BridgeController::status() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    BridgeStatusView view = session_.view();
    view.program = origin_.origin();
    return view;
}

// uses-cert: stamp GOLD 3412-A74C-D9F5-3FF2
bool BridgeController::awaitOpen(std::chrono::milliseconds wait)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return opened_.wait_for(lock, wait, [this] {
        return session_.view().state != BridgeState::Closed;
    });
}

/// The mutex must be held.
// uses-cert: stamp GOLD 406B-67DC-CBDF-59A1
std::expected<void, BridgeError> BridgeController::guardsAllow() const
{
    if (!guards_.power.analogOn()) {
        return std::unexpected(BridgeError::AnalogOff);
    }
    if (guards_.update.inProgress()) {
        return std::unexpected(BridgeError::UpdateRunning);
    }
    if (guards_.u14.activity() == U14Activity::Busy) {
        return std::unexpected(BridgeError::U14Busy);
    }
    if (guards_.memory.largestFreeBlock() < kSigmaMinFreeBlock) {
        return std::unexpected(BridgeError::NoMemory);
    }
    return {};
}

}  // namespace dsp
