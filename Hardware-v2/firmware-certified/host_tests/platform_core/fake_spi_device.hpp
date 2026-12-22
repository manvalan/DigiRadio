// uses-cert: stamp-file GOLD FD3F-F794-9812-9136
/// @file
/// Test double of one SPI device. It returns the scripted reply bytes and
/// records every byte the driver sent. The chip select line is released
/// after every call, also when the call fails.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <span>
#include <vector>

#include "platform/byte_count.hpp"
#include "platform/platform_error.hpp"
#include "platform/spi_device.hpp"

namespace platform_test {

/// SPI device fake with a scripted reply and a record of the bytes sent.
/// Bookkeeping is mutable, so that the transfer can stay a query.
// uses-cert: stamp GOLD 5ED4-4D6F-6571-25BB
class FakeSpiDevice final : public platform::ISpiDevice {
public:
    /// Sets the bytes the device answers with, oldest first.
    // uses-cert: stamp GOLD FE56-DBD6-D090-31A4
    void setReply(std::vector<std::uint8_t> bytes)
    {
        reply_ = std::move(bytes);
    }

    /// Makes the next transfer fail with the given error. The bytes it
    /// clocks out are still recorded.
    // uses-cert: stamp GOLD 4B9D-7FC4-B1C3-6338
    void failNext(platform::PlatformError error) noexcept { forced_ = error; }

    /// Every byte the driver sent, in order.
    // uses-cert: stamp GOLD 043B-0EED-5D76-442C
    [[nodiscard]] const std::vector<std::uint8_t>& sent() const noexcept
    {
        return sent_;
    }

    /// True once a transfer has ended, so the chip select is high again.
    // uses-cert: stamp GOLD 79AE-75D7-B48D-6102
    [[nodiscard]] bool chipSelectReleased() const noexcept
    {
        return chipSelectReleased_;
    }

    /// Records the bytes sent, then returns the scripted reply, or the
    /// forced error. Chip select is released before either result.
    // uses-cert: stamp GOLD 9D18-D6F0-9F8E-6AA1
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        recordSent(out);
        const auto error = takeForcedError();
        releaseChipSelect();
        if (error) {
            return std::unexpected(*error);
        }
        return platform::byteCount(deliver(in));
    }

private:
    /// Appends the bytes to the record of the bytes sent.
    // uses-cert: stamp GOLD 4328-A99B-8CC3-C8C0
    void recordSent(std::span<const std::uint8_t> out) const
    {
        sent_.insert(sent_.end(), out.begin(), out.end());
    }

    /// Returns the forced error, if any, and clears it.
    // uses-cert: stamp GOLD 0880-D9E1-73F1-7EB7
    [[nodiscard]] std::optional<platform::PlatformError> takeForcedError()
        const noexcept
    {
        return std::exchange(forced_, std::nullopt);
    }

    /// Marks the chip select as released at the end of a call.
    // uses-cert: stamp GOLD B518-BEA6-6477-E124
    void releaseChipSelect() const noexcept { chipSelectReleased_ = true; }

    /// Copies the scripted reply into the buffer. Returns the number of
    /// bytes copied, which is short when the reply is shorter.
    // uses-cert: stamp GOLD A877-AFEE-9120-5526
    [[nodiscard]] std::size_t deliver(std::span<std::uint8_t> in) const
    {
        const std::size_t count = std::min(in.size(), reply_.size());
        std::copy_n(reply_.begin(), count, in.begin());
        return count;
    }

    std::vector<std::uint8_t> reply_;
    mutable std::vector<std::uint8_t> sent_;
    mutable std::optional<platform::PlatformError> forced_;
    mutable bool chipSelectReleased_ = false;
};

}  // namespace platform_test
