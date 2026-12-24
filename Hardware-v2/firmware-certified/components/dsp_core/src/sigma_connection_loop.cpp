// uses-cert: stamp-file GOLD 7D59-F8E8-C7E6-2E05
/// @file
/// Serves one client of the bridge.

#include "dsp/sigma_connection_loop.hpp"

#include <utility>

#include "dsp/bridge_constants.hpp"
#include "dsp/sigma_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 3351-C3AE-55B4-CC65
void SigmaConnectionLoop::serve(ISigmaConnection& connection)
{
    Stream stream{connection};
    stream.chunk.resize(kSigmaReceiveBytes);
    while (control_.status().state == BridgeState::Connected) {
        if (!pump(stream)) {
            return;
        }
    }
}

/// Takes the next bytes of the client, if any came.
// uses-cert: stamp GOLD A92F-CEB2-1063-3BD8
SigmaConnectionLoop::Kept SigmaConnectionLoop::pump(Stream& stream)
{
    const auto got = stream.connection.receive(stream.chunk, kSigmaPoll);
    if (!got) {
        return got.error() == SocketError::TimedOut
            ? Kept{} : std::unexpected(Drop{});
    }
    const auto bytes = std::span{stream.chunk}.first(got->value());
    if (!stream.parser.feed(bytes)) {
        return std::unexpected(Drop{});
    }
    return answerAll(stream);
}

// uses-cert: stamp GOLD 2CA0-2A46-C13D-A413
SigmaConnectionLoop::Kept SigmaConnectionLoop::answerAll(Stream& stream)
{
    while (auto request = stream.parser.next()) {
        stream.parser.drop();
        const Kept kept = answer(std::move(*request), stream.connection);
        if (!kept) {
            return kept;
        }
    }
    if (!stream.parser.status()) {
        return std::unexpected(Drop{});
    }
    return {};
}

/// A reply with bytes is sent; one without tells by its outcome whether the
/// write reached the chip.
// uses-cert: stamp GOLD 354A-BA89-5FCC-1049
SigmaConnectionLoop::Kept SigmaConnectionLoop::answer(
    SigmaRequest request, ISigmaConnection& connection)
{
    const auto reply =
        exchange_.exchange(std::move(request), kSigmaExchangeWait);
    if (!reply) {
        return std::unexpected(Drop{});
    }
    const bool delivered = reply->response.empty()
        ? reply->outcome.has_value()
        : connection.send(reply->response).has_value();
    if (!delivered) {
        return std::unexpected(Drop{});
    }
    return {};
}

}  // namespace dsp
