// uses-cert: stamp-file GOLD 9C8C-478B-303B-4323
/// @file
/// State machine of one opening of the bridge. Pure.
#pragma once

#include <expected>
#include <optional>

#include "dsp/boot_instant.hpp"
#include "dsp/bridge_types.hpp"

namespace dsp {

/// Closed, then Listening and Connected until a close. Nothing is stored:
/// a restart finds it closed.
// uses-cert: stamp GOLD A896-58A0-5764-7438
class BridgeSession {
public:
    /// Opens it, or AlreadyOpen: a second opening changes nothing.
    std::expected<void, BridgeError> open(
        const BridgeOpenRequest& request, BootInstant now);

    /// Takes the client: Closed, WrongPeer, or Busy while one is served.
    std::expected<void, BridgeError> connect(const Ipv4Address& peer);

    /// The client is gone; the bridge listens again.
    void disconnect();

    /// An admitted request was carried out: the idle time starts again.
    void activity(BootInstant now);

    /// Closes it and remembers why. A closed bridge keeps its first reason.
    void close(BridgeCloseReason reason);

    /// Why an open bridge must close now, if it must.
    [[nodiscard]] std::optional<BridgeCloseReason> expiry(
        const BridgeConditions& conditions, BootInstant now) const;

    /// State, scope and last reason; the program origin is not filled.
    [[nodiscard]] BridgeStatusView view() const;

private:
    BridgeState state_ = BridgeState::Closed;
    std::optional<BridgeOpenRequest> request_{};
    BootInstant lastActivity_{};
    BridgeCloseReason closed_ = BridgeCloseReason::None;
};

}  // namespace dsp
