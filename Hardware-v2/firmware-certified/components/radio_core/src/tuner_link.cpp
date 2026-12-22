// uses-cert: stamp-file GOLD 16BC-F5FB-DEA9-6A0F
/// @file
/// The way of a tuner to the chip.

#include "radio/tuner_link.hpp"

namespace radio {

// uses-cert: stamp GOLD C371-1CB8-C787-3B9B
TunerLink::TunerLink(SiTransport& transport,
                     const IBootStatus& boot,
                     StcWaiter& stc,
                     Band band) noexcept
    : transport_(transport), boot_(boot), stc_(stc), band_(band)
{
}

// uses-cert: stamp GOLD EBA8-2FED-B04D-5726
RadioStatus TunerLink::requireBand() const noexcept
{
    return requireBooted(boot_, band_);
}

// uses-cert: stamp GOLD 5688-F672-A6FA-C267
RadioStatus TunerLink::send(const SiCommand& command)
{
    return transport_.send(command);
}

// uses-cert: stamp GOLD A37D-3AE2-D9BD-EC2F
RadioStatus TunerLink::sendBytes(std::span<const std::uint8_t> bytes)
{
    return transport_.sendBytes(bytes);
}

// uses-cert: stamp GOLD EBDA-40D1-93D0-DC99
RadioStatus TunerLink::waitStc(core::Delay<core::ms> timeout)
{
    return stc_.wait(timeout);
}

// uses-cert: stamp GOLD 3F72-DDE5-D393-6F58
RadioResult<TuneProgress> TunerLink::pollStc()
{
    return stc_.poll();
}

// uses-cert: stamp GOLD 5474-D6B4-FCB6-096C
RadioResult<SiReply> TunerLink::read(std::span<std::uint8_t> buffer)
{
    return transport_.readReply(buffer).and_then([](const SiReply& reply) {
        return reply.accepted().transform([&] { return reply; });
    });
}

// uses-cert: stamp GOLD 462B-3079-C3E3-FB4E
RadioResult<SiReply> TunerLink::query(const SiCommand& command,
                                      std::span<std::uint8_t> buffer)
{
    return send(command).and_then([&] { return read(buffer); });
}

}  // namespace radio
