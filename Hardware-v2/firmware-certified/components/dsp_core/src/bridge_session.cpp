// uses-cert: stamp-file GOLD 6B84-EB10-93D8-0619
/// @file
/// State machine of one opening of the bridge.

#include "dsp/bridge_session.hpp"

#include "dsp/bridge_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD EB36-8BFA-D6F1-11F6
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

// uses-cert: stamp GOLD A2E3-66FD-71CB-2CEA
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

// uses-cert: stamp GOLD ABFB-8807-3819-AE1C
void BridgeSession::disconnect()
{
    if (state_ == BridgeState::Connected) {
        state_ = BridgeState::Listening;
    }
}

// uses-cert: stamp GOLD 1CEC-8F8D-709F-30C1
void BridgeSession::activity(BootInstant now)
{
    lastActivity_ = now;
}

// uses-cert: stamp GOLD 1C59-F612-9272-B8FA
void BridgeSession::close(BridgeCloseReason reason)
{
    if (state_ == BridgeState::Closed) {
        return;
    }
    state_ = BridgeState::Closed;
    request_.reset();
    closed_ = reason;
}

// uses-cert: stamp GOLD 48EE-67BC-ED63-250F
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

// uses-cert: stamp GOLD BA78-48F5-B8DE-E1A1
BridgeStatusView BridgeSession::view() const
{
    BridgeStatusView view{state_, std::nullopt, closed_};
    if (request_) {
        view.scope = request_->scope;
    }
    return view;
}

}  // namespace dsp
