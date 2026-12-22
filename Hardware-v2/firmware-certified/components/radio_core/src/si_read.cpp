// uses-cert: stamp-file GOLD 2304-6110-8C8D-B760
/// @file
/// One read of the Si4684.

#include "radio/si_read.hpp"

namespace radio {

// uses-cert: stamp GOLD 859F-C91C-E6B5-33E9
RadioResult<SiReply> readSiReply(platform::ISpiDevice& bus,
                                 std::span<const std::uint8_t> zeros,
                                 std::span<std::uint8_t> buffer)
{
    const auto received = bus.transfer(zeros, buffer);
    if (!received) {
        return std::unexpected(RadioError::Bus);
    }
    const auto length = static_cast<std::size_t>(received->value());
    return SiReply::parse(buffer.first(length));
}

}  // namespace radio
