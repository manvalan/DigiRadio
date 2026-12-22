// uses-cert: stamp-file GOLD D41E-45A8-BE70-5BE3
/// @file
/// The loop of the network task of the bridge, over the socket ports.
#pragma once

#include <cstdint>

#include "dsp/bridge_controller.hpp"
#include "dsp/net_address.hpp"
#include "dsp/sigma_connection_loop.hpp"
#include "dsp/sigma_ports.hpp"

namespace dsp {

/// Listens only while the bridge is open, and serves one client at a time,
/// the peer of the opening.
// uses-cert: stamp GOLD 3B60-ABEC-067E-4648
class SigmaServer {
public:
    /// Listener, loop and control must outlive this object.
    // uses-cert: stamp GOLD 5076-11B3-E7C9-3B5C
    SigmaServer(ISigmaListener& listener, SigmaConnectionLoop& loop,
        BridgeController& control, TcpPort port) noexcept
        : listener_(listener), loop_(loop), control_(control), port_(port) {}

    /// One turn: waits for the bridge to open, listens, and serves the
    /// client that came. With the bridge closed it stops listening. A
    /// socket that cannot listen or accept closes the bridge.
    void runOnce();

private:
    /// State of the listening socket.
    enum class Socket : std::uint8_t { Closed, Listening };

    void stopListening();
    void listen();
    void acceptClient();
    void welcome(SigmaPeer& peer);

    ISigmaListener& listener_;
    SigmaConnectionLoop& loop_;
    BridgeController& control_;
    TcpPort port_;
    Socket socket_ = Socket::Closed;
};

}  // namespace dsp
