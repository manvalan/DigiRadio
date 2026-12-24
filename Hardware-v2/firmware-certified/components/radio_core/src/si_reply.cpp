// uses-cert: stamp-file GOLD 8798-63EF-D6C9-41F4
/// @file
/// Reading of the Si4684 reply bytes.

#include "radio/si_reply.hpp"

#include <algorithm>

namespace radio {

// uses-cert: stamp GOLD D0BE-F2CA-8058-678D
SiReply::SiReply(const std::array<std::uint8_t, kStatusBytes>& status,
                 std::span<const std::uint8_t> payload) noexcept
    : status_(status), payload_(payload)
{
}

// uses-cert: stamp GOLD 3970-BF51-10AE-E5B8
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

// uses-cert: stamp GOLD DAAC-3D53-887C-67AC
const std::array<std::uint8_t, kStatusBytes>& SiReply::status() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD A726-6E9C-298E-E5BA
std::span<const std::uint8_t> SiReply::payload() const noexcept
{
    return payload_;
}

// uses-cert: stamp GOLD 307C-9158-FA12-31C9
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
