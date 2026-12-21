// uses-cert: stamp-file GOLD F4DF-45B3-BFC5-E30D
/// @file
/// One read of the Si4684.

#include "radio/si_read.hpp"

namespace radio {

// uses-cert: stamp GOLD 8EEA-A9BB-B6FB-FDD5
RadioResult<SiReply> readSiReply(platform::ISpiDevice& bus,
                                 std::span<const std::uint8_t> zeros,
                                 std::span<std::uint8_t> buffer)
{
    const auto received = bus.transfer(zeros, buffer);
    if (!received) {
        return std::unexpected(RadioError::Bus);
    }
    return SiReply::parse(buffer.first(*received));
}

}  // namespace radio
