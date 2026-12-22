// uses-cert: stamp-file GOLD D824-F83B-57DD-7AD6
/// @file
/// Release from deep power-down and cooperative wait for the end of a write.
#include "storage/flash_bring_up.hpp"

#include "platform/byte_count.hpp"

#include <array>
#include <cstdint>
#include <expected>

namespace storage {

// uses-cert: stamp GOLD 8590-BD0D-D9E1-3BB2
platform::PlatformStatus FlashBringUp::wake()
{
    const std::array<std::uint8_t, 1> out{kOpReleasePowerDown};
    std::array<std::uint8_t, 1> in{};
    const auto sent = spi_.transfer(out, in);
    if (!sent) {
        return std::unexpected{sent.error()};
    }
    yield_.yieldFor(kReleaseWaitMs);
    return {};
}

// uses-cert: stamp GOLD 4946-4586-A0A2-0A2B
platform::PlatformStatus FlashBringUp::settle()
{
    const std::uint32_t start = clock_.nowMs();
    auto busy = writing();
    while (busy && *busy) {
        if (clock_.nowMs() - start >= kSectorEraseTimeoutMs) {
            return std::unexpected{platform::PlatformError::Timeout};
        }
        yield_.yieldFor(kStatusPollMs);
        busy = writing();
    }
    if (!busy) {
        return std::unexpected{busy.error()};
    }
    return {};
}

// uses-cert: stamp GOLD EF2D-036F-E990-FA91
platform::PlatformResult<bool> FlashBringUp::writing()
{
    const std::array<std::uint8_t, 2> out{kOpReadStatus, kDummyByte};
    std::array<std::uint8_t, 2> in{};
    const auto count = spi_.transfer(out, in);
    if (!count) {
        return std::unexpected{count.error()};
    }
    if (*count != platform::byteCount(in.size())) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return (in.back() & kWipBit) != 0;
}

}  // namespace storage
