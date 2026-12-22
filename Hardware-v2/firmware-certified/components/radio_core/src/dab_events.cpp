// uses-cert: stamp-file GOLD F877-7291-D2D2-DFF6
/// @file
/// The DAB events.

#include "radio/dab_events.hpp"

#include "radio/dab_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD A200-C364-4E52-79ED
DabEventFlags::DabEventFlags(std::uint8_t byte) noexcept
    : bits_(byte & kEventKnownBits)
{
}

// uses-cert: stamp GOLD A09A-A905-9B86-E4AC
std::uint8_t DabEventFlags::bits() const noexcept
{
    return bits_;
}

// uses-cert: stamp GOLD 1348-83A2-B1C1-8285
bool DabEventFlags::hasServiceList() const noexcept
{
    return (bits_ & kEventServiceListBit) != 0;
}

// uses-cert: stamp GOLD 3A60-5E5F-F5EB-9218
bool DabEventFlags::hasLinkingNews() const noexcept
{
    return (bits_ & ~kEventServiceListBit) != 0;
}

// uses-cert: stamp GOLD F0EE-2438-DE3B-C5B2
DabEventFlags DabEventFlags::with(DabEventFlags other) const noexcept
{
    return DabEventFlags(static_cast<std::uint8_t>(bits_ | other.bits_));
}

// uses-cert: stamp GOLD 34C8-667D-B438-9117
void DabEventLog::add(DabEventFlags news) noexcept
{
    pending_ = pending_.with(news);
}

// uses-cert: stamp GOLD 20A7-0147-4435-77C6
DabEventFlags DabEventLog::pending() const noexcept
{
    return pending_;
}

// uses-cert: stamp GOLD D6AF-FFF6-F5DE-03A1
void DabEventLog::clear() noexcept
{
    pending_ = DabEventFlags{};
}

// uses-cert: stamp GOLD DCDD-7D25-AEC4-48FE
RadioResult<DabEventFlags> parseEventStatus(const SiReply& reply) noexcept
{
    const auto payload = reply.payload();
    if (payload.size() < kEventPayloadBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return DabEventFlags(payload[kEventFlagsAt]);
}

}  // namespace radio
