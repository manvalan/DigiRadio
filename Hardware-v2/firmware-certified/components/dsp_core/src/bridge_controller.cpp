// uses-cert: stamp-file GOLD 38F8-B5F3-753A-0CFD
/// @file
/// The one way into the bridge session, safe between tasks.

#include "dsp/bridge_controller.hpp"

#include "dsp/bridge_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD E467-6AB8-C628-A116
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

// uses-cert: stamp GOLD D45C-FE55-2F35-7091
void BridgeController::close(const platform::ExplicitCommand& /*command*/)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.close(BridgeCloseReason::Command);
}

// uses-cert: stamp GOLD 44B7-A0FE-1C1D-CD13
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

// uses-cert: stamp GOLD B43F-902E-8F69-5CEF
std::expected<void, BridgeError> BridgeController::connect(
    const Ipv4Address& peer)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return session_.connect(peer);
}

// uses-cert: stamp GOLD 3413-C6F4-0D54-0F1A
void BridgeController::disconnect()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.disconnect();
}

// uses-cert: stamp GOLD B901-5A50-04E8-48A6
void BridgeController::activity()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.activity(clock_.now());
}

// uses-cert: stamp GOLD 8A5D-8D92-1DA2-6277
void BridgeController::listenFailed()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    session_.close(BridgeCloseReason::ListenFailed);
}

// uses-cert: stamp GOLD 4B76-EB92-9F47-3F8E
BridgeStatusView BridgeController::status() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    BridgeStatusView view = session_.view();
    view.program = origin_.origin();
    return view;
}

// uses-cert: stamp GOLD 0A05-4B75-5BF2-0226
bool BridgeController::awaitOpen(std::chrono::milliseconds wait)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return opened_.wait_for(lock, wait, [this] {
        return session_.view().state != BridgeState::Closed;
    });
}

/// The mutex must be held.
// uses-cert: stamp GOLD 3C1D-4046-DA9D-5ABF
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
