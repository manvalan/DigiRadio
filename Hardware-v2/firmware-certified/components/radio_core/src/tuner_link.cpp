// uses-cert: stamp-file GOLD 4DE1-93F6-76A1-E513
/// @file
/// The way of a tuner to the chip.

#include "radio/tuner_link.hpp"

namespace radio {

// uses-cert: stamp GOLD EA8C-DE3A-D25A-D7AC
TunerLink::TunerLink(SiTransport& transport,
                     const IBootStatus& boot,
                     StcWaiter& stc,
                     Band band) noexcept
    : transport_(transport), boot_(boot), stc_(stc), band_(band)
{
}

// uses-cert: stamp GOLD 594F-45E9-7451-5FAC
RadioStatus TunerLink::requireBand() const noexcept
{
    return requireBooted(boot_, band_);
}

// uses-cert: stamp GOLD 9B27-FAA3-481F-13AF
RadioStatus TunerLink::send(const SiCommand& command)
{
    return transport_.send(command);
}

// uses-cert: stamp GOLD 5D0B-2AA6-FA3D-2F34
RadioStatus TunerLink::sendBytes(std::span<const std::uint8_t> bytes)
{
    return transport_.sendBytes(bytes);
}

// uses-cert: stamp GOLD C4E3-F4C5-B393-A516
RadioStatus TunerLink::waitStc(core::Delay<core::ms> timeout)
{
    return stc_.wait(timeout);
}

// uses-cert: stamp GOLD F355-EA76-6CF3-740A
RadioResult<SiReply> TunerLink::read(std::span<std::uint8_t> buffer)
{
    return transport_.readReply(buffer).and_then([](const SiReply& reply) {
        return reply.accepted().transform([&] { return reply; });
    });
}

// uses-cert: stamp GOLD A996-E3F5-E3F2-E2B6
RadioResult<SiReply> TunerLink::query(const SiCommand& command,
                                      std::span<std::uint8_t> buffer)
{
    return send(command).and_then([&] { return read(buffer); });
}

}  // namespace radio
