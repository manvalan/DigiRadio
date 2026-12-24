// uses-cert: stamp-file GOLD CAA0-0B7B-E60B-FE0A
/// @file
/// Test double of one UART port. Bytes that the test queues are handed to
/// the driver in order; the bytes the driver writes are recorded. The
/// timeout is not waited for: an empty queue times out at once.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <span>
#include <vector>

#include "platform/byte_count.hpp"
#include "platform/platform_error.hpp"
#include "platform/uart_port.hpp"

namespace platform_test {

/// UART fake with a queue of incoming bytes and a record of written bytes.
// uses-cert: stamp GOLD 2749-409D-3AAF-3745
class FakeUart final : public platform::IUart {
public:
    /// Adds bytes to the end of the queue of incoming bytes.
    // uses-cert: stamp GOLD 3F4F-1C2F-117E-D8B5
    void queueIncoming(std::vector<std::uint8_t> bytes)
    {
        incoming_.insert(incoming_.end(), bytes.begin(), bytes.end());
    }

    /// Every byte the driver wrote, in order.
    // uses-cert: stamp GOLD 3DA8-2613-05DD-AB13
    [[nodiscard]] const std::vector<std::uint8_t>& written() const noexcept
    {
        return written_;
    }

    /// Records the bytes and reports them all as sent.
    // uses-cert: stamp GOLD 6FD2-C765-17BC-FCF8
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> write(
        std::span<const std::uint8_t> data) override
    {
        written_.insert(written_.end(), data.begin(), data.end());
        return platform::byteCount(data.size());
    }

    /// Moves queued bytes into the buffer. An empty queue is a Timeout, and
    /// so is an empty buffer that is not a request for zero bytes.
    // uses-cert: stamp GOLD CDE9-1880-20F0-C7BB
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> read(
        std::span<std::uint8_t> buffer, platform::RxTimeout) override
    {
        if (incoming_.empty()) {
            return std::unexpected(platform::PlatformError::Timeout);
        }
        if (buffer.empty()) {
            return std::unexpected(platform::PlatformError::BadArgument);
        }
        const std::size_t count = std::min(buffer.size(), incoming_.size());
        const auto last = std::next(
            incoming_.begin(), static_cast<std::ptrdiff_t>(count));
        std::copy(incoming_.begin(), last, buffer.begin());
        incoming_.erase(incoming_.begin(), last);
        return platform::byteCount(count);
    }

private:
    std::vector<std::uint8_t> incoming_;
    std::vector<std::uint8_t> written_;
};

}  // namespace platform_test
