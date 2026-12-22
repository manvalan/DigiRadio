// uses-cert: stamp-file GOLD 38F8-B5F3-753A-0CFD
/// @file
/// The one way into the bridge session, safe between tasks.

#include "dsp/bridge_controller.hpp"

#include "dsp/bridge_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 91CB-9F44-C7DE-FFB5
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

// uses-cert: stamp GOLD 9CF9-685B-2B57-F836
void BridgeController::close(const platform::ExplicitCommand& /*command*/)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.close(BridgeCloseReason::Command);
}

// uses-cert: stamp GOLD 1D45-B707-91A9-479E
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

// uses-cert: stamp GOLD 8D1C-014E-1FD9-2120
std::expected<void, BridgeError> BridgeController::connect(
    const Ipv4Address& peer)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return session_.connect(peer);
}

// uses-cert: stamp GOLD C2F8-1B21-821F-1B20
void BridgeController::disconnect()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.disconnect();
}

// uses-cert: stamp GOLD 690C-C45D-0B9E-6EFA
void BridgeController::activity()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.activity(clock_.now());
}

// uses-cert: stamp GOLD E931-A413-C6BD-D836
void BridgeController::listenFailed()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.close(BridgeCloseReason::ListenFailed);
}

// uses-cert: stamp GOLD 2788-A1DA-1C8C-DEAE
BridgeStatusView BridgeController::status() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    BridgeStatusView view = session_.view();
    view.program = origin_.origin();
    return view;
}

// uses-cert: stamp GOLD F3C8-3130-99C2-1317
bool BridgeController::awaitOpen(std::chrono::milliseconds wait)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return opened_.wait_for(lock, wait, [this] {
        return session_.view().state != BridgeState::Closed;
    });
}

/// The mutex must be held.
// uses-cert: stamp GOLD 3057-E341-C228-51FB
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
