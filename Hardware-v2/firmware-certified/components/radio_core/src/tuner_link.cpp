// uses-cert: stamp-file GOLD 0E85-8BD3-B3E4-40A2
/// @file
/// The way of a tuner to the chip.

#include "radio/tuner_link.hpp"

namespace radio {

// uses-cert: stamp GOLD 4810-CE6C-0EBC-A52C
TunerLink::TunerLink(SiTransport& transport,
                     const IBootStatus& boot,
                     StcWaiter& stc,
                     Band band) noexcept
    : transport_(transport), boot_(boot), stc_(stc), band_(band)
{
}

// uses-cert: stamp GOLD 7C52-AB2F-C183-2FFA
RadioStatus TunerLink::requireBand() const noexcept
{
    return requireBooted(boot_, band_);
}

// uses-cert: stamp GOLD 5CF1-A2CF-E4C0-1EAC
RadioStatus TunerLink::send(const SiCommand& command)
{
    return transport_.send(command);
}

// uses-cert: stamp GOLD 0898-C17B-69EA-E388
RadioStatus TunerLink::sendBytes(std::span<const std::uint8_t> bytes)
{
    return transport_.sendBytes(bytes);
}

// uses-cert: stamp GOLD 6A07-01C7-EE44-FE5E
RadioStatus TunerLink::waitStc(std::uint64_t timeoutMs)
{
    return stc_.wait(timeoutMs);
}

// uses-cert: stamp GOLD 8055-17B8-C7F2-2399
RadioResult<SiReply> TunerLink::read(std::span<std::uint8_t> buffer)
{
    return transport_.readReply(buffer).and_then([](const SiReply& reply) {
        return reply.accepted().transform([&] { return reply; });
    });
}

// uses-cert: stamp GOLD 73E2-FE42-DE6B-AF03
RadioResult<SiReply> TunerLink::query(const SiCommand& command,
                                      std::span<std::uint8_t> buffer)
{
    return send(command).and_then([&] { return read(buffer); });
}

}  // namespace radio
