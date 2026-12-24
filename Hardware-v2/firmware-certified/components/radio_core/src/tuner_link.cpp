// uses-cert: stamp-file GOLD 9F0F-2A67-2732-BFB8
/// @file
/// The way of a tuner to the chip.

#include "radio/tuner_link.hpp"

namespace radio {

// uses-cert: stamp GOLD 9443-C946-8AB6-1509
TunerLink::TunerLink(SiTransport& transport,
                     const IBootStatus& boot,
                     StcWaiter& stc,
                     Band band) noexcept
    : transport_(transport), boot_(boot), stc_(stc), band_(band)
{
}

// uses-cert: stamp GOLD 98EB-8A41-A93A-C544
RadioStatus TunerLink::requireBand() const noexcept
{
    return requireBooted(boot_, band_);
}

// uses-cert: stamp GOLD EE24-FA66-8B98-4812
RadioStatus TunerLink::send(const SiCommand& command)
{
    return transport_.send(command);
}

// uses-cert: stamp GOLD D295-D6D1-7ACC-B7A8
RadioStatus TunerLink::sendBytes(std::span<const std::uint8_t> bytes)
{
    return transport_.sendBytes(bytes);
}

// uses-cert: stamp GOLD EB79-3363-AAFC-2EF1
RadioStatus TunerLink::waitStc(core::Delay<core::ms> timeout)
{
    return stc_.wait(timeout);
}

// uses-cert: stamp GOLD 00A9-E7D9-C35B-C6DA
RadioResult<TuneProgress> TunerLink::pollStc()
{
    return stc_.poll();
}

// uses-cert: stamp GOLD 061A-0B2A-784F-4540
RadioResult<SiReply> TunerLink::read(std::span<std::uint8_t> buffer)
{
    return transport_.readReply(buffer).and_then([](const SiReply& reply) {
        return reply.accepted().transform([&] { return reply; });
    });
}

// uses-cert: stamp GOLD B967-96BE-8A58-2197
RadioResult<SiReply> TunerLink::query(const SiCommand& command,
                                      std::span<std::uint8_t> buffer)
{
    return send(command).and_then([&] { return read(buffer); });
}

}  // namespace radio
