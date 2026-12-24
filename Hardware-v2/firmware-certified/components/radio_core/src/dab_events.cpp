// uses-cert: stamp-file GOLD 5BFC-6E15-CA87-A95A
/// @file
/// The DAB events.

#include "radio/dab_events.hpp"

#include "radio/dab_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD B042-2C18-C140-D592
DabEventFlags::DabEventFlags(std::uint8_t byte) noexcept
    : bits_(byte & kEventKnownBits)
{
}

// uses-cert: stamp GOLD 143B-DF50-83D0-DF58
std::uint8_t DabEventFlags::bits() const noexcept
{
    return bits_;
}

// uses-cert: stamp GOLD C5F3-55FF-7F6D-510E
bool DabEventFlags::hasServiceList() const noexcept
{
    return (bits_ & kEventServiceListBit) != 0;
}

// uses-cert: stamp GOLD 04B6-F2B5-5C39-A4E2
bool DabEventFlags::hasLinkingNews() const noexcept
{
    return (bits_ & ~kEventServiceListBit) != 0;
}

// uses-cert: stamp GOLD BCA6-2B88-991B-A122
DabEventFlags DabEventFlags::with(DabEventFlags other) const noexcept
{
    return DabEventFlags(static_cast<std::uint8_t>(bits_ | other.bits_));
}

// uses-cert: stamp GOLD 6408-B2E2-96E4-150D
void DabEventLog::add(DabEventFlags news) noexcept
{
    pending_ = pending_.with(news);
}

// uses-cert: stamp GOLD 2BC4-C171-9C20-F52F
DabEventFlags DabEventLog::pending() const noexcept
{
    return pending_;
}

// uses-cert: stamp GOLD 1797-E246-F991-8827
void DabEventLog::clear() noexcept
{
    pending_ = DabEventFlags{};
}

// uses-cert: stamp GOLD 039E-6CD7-39AE-55F7
RadioResult<DabEventFlags> parseEventStatus(const SiReply& reply) noexcept
{
    const auto payload = reply.payload();
    if (payload.size() < kEventPayloadBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return DabEventFlags(payload[kEventFlagsAt]);
}

}  // namespace radio
