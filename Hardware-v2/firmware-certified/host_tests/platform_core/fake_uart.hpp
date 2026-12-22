// uses-cert: stamp-file GOLD 9C5C-80D6-9BFD-5FD7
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
// uses-cert: stamp GOLD 0699-8834-E922-9CE0
class FakeUart final : public platform::IUart {
public:
    /// Adds bytes to the end of the queue of incoming bytes.
    // uses-cert: stamp GOLD 94FD-9A85-2734-9BDE
    void queueIncoming(std::vector<std::uint8_t> bytes)
    {
        incoming_.insert(incoming_.end(), bytes.begin(), bytes.end());
    }

    /// Every byte the driver wrote, in order.
    // uses-cert: stamp GOLD C004-BDE9-BE73-BFAC
    [[nodiscard]] const std::vector<std::uint8_t>& written() const noexcept
    {
        return written_;
    }

    /// Records the bytes and reports them all as sent.
    // uses-cert: stamp GOLD F802-4729-2837-6FED
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> write(
        std::span<const std::uint8_t> data) override
    {
        written_.insert(written_.end(), data.begin(), data.end());
        return platform::byteCount(data.size());
    }

    /// Moves queued bytes into the buffer. An empty queue is a Timeout, and
    /// so is an empty buffer that is not a request for zero bytes.
    // uses-cert: stamp GOLD 4634-A80B-9204-9EE2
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
