// uses-cert: stamp-file GOLD 3D91-3910-88B4-753F
/// @file
/// One query of the chip.

#include "tuner_io.hpp"

namespace radio {

// uses-cert: stamp GOLD 24DE-6B82-B2DA-FCCD
RadioResult<SiReply> querySi(SiTransport& transport,
                             const SiCommand& query,
                             std::span<std::uint8_t> buffer)
{
    return transport.send(query)
        .and_then([&] { return transport.readReply(buffer); })
        .and_then([](const SiReply& reply) {
            return reply.accepted().transform([&] { return reply; });
        });
}

}  // namespace radio
