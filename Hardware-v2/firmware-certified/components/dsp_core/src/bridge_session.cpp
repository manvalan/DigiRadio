// uses-cert: stamp-file GOLD BE74-77AE-C2CE-B2B9
/// @file
/// State machine of one opening of the bridge.

#include "dsp/bridge_session.hpp"

#include "dsp/bridge_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD C2B3-6674-9A4E-D6DD
std::expected<void, BridgeError> BridgeSession::open(
    const BridgeOpenRequest& request, BootInstant now)
{
    if (state_ != BridgeState::Closed) {
        return std::unexpected(BridgeError::AlreadyOpen);
    }
    state_ = BridgeState::Listening;
    request_ = request;
    lastActivity_ = now;
    closed_ = BridgeCloseReason::None;
    return {};
}

// uses-cert: stamp GOLD 679C-3C00-A17C-8EB8
std::expected<void, BridgeError> BridgeSession::connect(
    const Ipv4Address& peer)
{
    if (!request_) {
        return std::unexpected(BridgeError::Closed);
    }
    if (request_->peer != peer) {
        return std::unexpected(BridgeError::WrongPeer);
    }
    if (state_ == BridgeState::Connected) {
        return std::unexpected(BridgeError::Busy);
    }
    state_ = BridgeState::Connected;
    return {};
}

// uses-cert: stamp GOLD 1555-AE2D-4AFC-2520
void BridgeSession::disconnect()
{
    if (state_ == BridgeState::Connected) {
        state_ = BridgeState::Listening;
    }
}

// uses-cert: stamp GOLD 17BB-BC4C-117E-E48C
void BridgeSession::activity(BootInstant now)
{
    lastActivity_ = now;
}

// uses-cert: stamp GOLD 7F5A-46E3-6EEB-34F9
void BridgeSession::close(BridgeCloseReason reason)
{
    if (state_ == BridgeState::Closed) {
        return;
    }
    state_ = BridgeState::Closed;
    request_.reset();
    closed_ = reason;
}

// uses-cert: stamp GOLD 0A33-8DA5-296A-F2E6
std::optional<BridgeCloseReason> BridgeSession::expiry(
    const BridgeConditions& conditions, BootInstant now) const
{
    if (state_ == BridgeState::Closed) {
        return std::nullopt;
    }
    if (conditions.supply == AnalogSupply::Off) {
        return BridgeCloseReason::AnalogOff;
    }
    if (conditions.update == UpdateState::Running) {
        return BridgeCloseReason::UpdateStarted;
    }
    if (now.since(lastActivity_) >= kBridgeIdle) {
        return BridgeCloseReason::Idle;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 447D-0337-4429-4B3F
BridgeStatusView BridgeSession::view() const
{
    BridgeStatusView view{state_, std::nullopt, closed_};
    if (request_) {
        view.scope = request_->scope;
    }
    return view;
}

}  // namespace dsp
