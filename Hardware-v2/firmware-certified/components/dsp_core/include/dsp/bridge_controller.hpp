// uses-cert: stamp-file GOLD F852-702F-5098-2A7F
/// @file
/// The one way into the bridge session, safe between tasks.
#pragma once

#include <chrono>
#include <condition_variable>
#include <expected>
#include <mutex>

#include "dsp/bridge_ports.hpp"
#include "dsp/bridge_session.hpp"
#include "dsp/dsp_clock.hpp"
#include "dsp/program_origin.hpp"
#include "platform/explicit_command.hpp"

namespace dsp {

/// Opens only on a person's command and only when the guards allow it. It
/// touches neither the bus nor a socket.
// uses-cert: stamp GOLD D5EB-4036-124B-0FCD
class BridgeController {
public:
    /// Everything must outlive this object.
    // uses-cert: stamp GOLD F907-0E0C-6F5F-4519
    BridgeController(BridgeGuards guards, const IDspClock& clock,
        IU14Trust& u14, const IProgramOrigin& origin) noexcept
        : guards_(guards), clock_(clock), u14_(u14), origin_(origin) {}

    /// Opens for one peer and scope and marks U14 unverified. AlreadyOpen,
    /// AnalogOff, UpdateRunning, U14Busy or NoMemory leave all as it was.
    std::expected<void, BridgeError> open(
        const platform::ExplicitCommand& command,
        const BridgeOpenRequest& request);

    /// Closes on a person's command.
    void close(const platform::ExplicitCommand& command);

    /// Closes an open bridge whose supply went off, whose firmware update
    /// started or that stayed idle too long. Called often by the DSP task.
    void supervise();

    /// Takes the client; see BridgeSession::connect.
    std::expected<void, BridgeError> connect(const Ipv4Address& peer);

    /// The client is gone.
    void disconnect();

    /// An admitted request was carried out.
    void activity();

    /// The socket could not be opened or accept on: the bridge closes.
    void listenFailed();

    /// The bridge now.
    [[nodiscard]] BridgeStatusView status() const;

    /// Waits until the bridge is open, at most this long; true when it is.
    [[nodiscard]] bool awaitOpen(std::chrono::milliseconds wait);

private:
    [[nodiscard]] std::expected<void, BridgeError> guardsAllow() const;

    mutable std::mutex mutex_;
    std::condition_variable opened_;
    BridgeSession session_;
    BridgeGuards guards_;
    const IDspClock& clock_;
    IU14Trust& u14_;
    const IProgramOrigin& origin_;
};

}  // namespace dsp
