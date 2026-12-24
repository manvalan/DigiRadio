// uses-cert: stamp-file GOLD C56C-D9FB-30BD-57A8
/// @file
/// The loop of the network task of the bridge.

#include "dsp/sigma_server.hpp"

#include "dsp/bridge_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD CCB2-EE76-D942-CFA0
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

// uses-cert: stamp GOLD 2F95-2040-25CE-084E
void SigmaServer::stopListening()
{
    if (socket_ == Socket::Listening) {
        listener_.close();
        socket_ = Socket::Closed;
    }
}

// uses-cert: stamp GOLD FC0F-7B6E-1E41-40D8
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

// uses-cert: stamp GOLD B00A-9773-A35D-9C44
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
// uses-cert: stamp GOLD D8FE-B45D-DD57-2F21
void SigmaServer::welcome(SigmaPeer& peer)
{
    if (control_.connect(peer.address)) {
        loop_.serve(*peer.connection);
        control_.disconnect();
    }
    peer.connection->close();
}

}  // namespace dsp
