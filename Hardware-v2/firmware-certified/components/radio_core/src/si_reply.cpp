// uses-cert: stamp-file GOLD 7485-A91E-F9B8-4A33
/// @file
/// Reading of the Si4684 reply bytes.

#include "radio/si_reply.hpp"

#include <algorithm>

namespace radio {

// uses-cert: stamp GOLD C7D4-3A03-2455-E5F7
SiReply::SiReply(const std::array<std::uint8_t, kStatusBytes>& status,
                 std::span<const std::uint8_t> payload) noexcept
    : status_(status), payload_(payload)
{
}

// uses-cert: stamp GOLD 8D6C-F8F5-64D8-9C0B
RadioResult<SiReply> SiReply::parse(
    std::span<const std::uint8_t> raw) noexcept
{
    if (raw.size() < kReplyLeadInBytes + kStatusBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    const auto body = raw.subspan(kReplyLeadInBytes);
    if (body.front() == kStatusMute) {
        return std::unexpected(RadioError::ChipMute);
    }
    std::array<std::uint8_t, kStatusBytes> status{};
    std::ranges::copy(body.first(kStatusBytes), status.begin());
    return SiReply(status, body.subspan(kStatusBytes));
}

// uses-cert: stamp GOLD FA0B-36B0-0E75-AB0B
const std::array<std::uint8_t, kStatusBytes>& SiReply::status() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD 17DA-431A-75C2-73B8
std::span<const std::uint8_t> SiReply::payload() const noexcept
{
    return payload_;
}

// uses-cert: stamp GOLD 58CB-6DA3-72D5-1642
RadioStatus SiReply::accepted() const noexcept
{
    const std::uint8_t first = status_.front();
    if ((first & kStatusCts) == 0) {
        return std::unexpected(RadioError::NotReady);
    }
    if ((first & kStatusErrCmd) != 0) {
        return std::unexpected(RadioError::CommandRejected);
    }
    return {};
}

}  // namespace radio
