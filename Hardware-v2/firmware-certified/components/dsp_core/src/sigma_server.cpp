// uses-cert: stamp-file GOLD 3308-B4C2-B84A-2FAF
/// @file
/// The loop of the network task of the bridge.

#include "dsp/sigma_server.hpp"

#include "dsp/bridge_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 26F6-DE43-D647-B992
void SigmaServer::runOnce()
{
    if (!control_.awaitOpen(kSigmaPoll)) {
        stopListening();
        return;
    }
    listen();
    if (socket_ == Socket::Listening) {
        acceptClient();
    }
}

// uses-cert: stamp GOLD 603A-A90E-AC30-9FE8
void SigmaServer::stopListening()
{
    if (socket_ == Socket::Listening) {
        listener_.close();
        socket_ = Socket::Closed;
    }
}

// uses-cert: stamp GOLD 78DC-7274-428C-A591
void SigmaServer::listen()
{
    if (socket_ == Socket::Listening) {
        return;
    }
    if (listener_.open(port_)) {
        socket_ = Socket::Listening;
    } else {
        control_.listenFailed();
    }
}

// uses-cert: stamp GOLD F62D-5818-E0EA-3BA5
void SigmaServer::acceptClient()
{
    auto accepted = listener_.accept(kSigmaPoll);
    if (!accepted) {
        control_.listenFailed();
        stopListening();
        return;
    }
    if (auto& peer = *accepted) {
        welcome(*peer);
    }
}

/// Any other peer is closed at once.
// uses-cert: stamp GOLD 6655-C53A-BAD6-7E0C
void SigmaServer::welcome(SigmaPeer& peer)
{
    if (control_.connect(peer.address)) {
        loop_.serve(*peer.connection);
        control_.disconnect();
    }
    peer.connection->close();
}

}  // namespace dsp
