// uses-cert: stamp-file GOLD 6CE1-FA07-0D9B-1BF1
/// @file
/// Test double of the radio SPI device: a scripted sequence of replies and a
/// record of every transfer.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

#include "fake_radio_time.hpp"
#include "platform/byte_count.hpp"
#include "platform/spi_device.hpp"

namespace radio_test {

/// Bytes of one transfer or of one reply.
using Bytes = std::vector<std::uint8_t>;

/// One transfer as the chip saw it.
// uses-cert: stamp GOLD D372-4EA3-B33A-A53B
struct Transfer {
    /// Bytes clocked out.
    Bytes out;
    /// Bytes asked for.
    std::size_t wanted;
    /// Time of the transfer on the fake clock.
    std::uint64_t atMs;
};

/// SPI device whose reads follow a script. A transfer that asks for no bytes
/// is a write and uses no reply. The last reply repeats.
// uses-cert: stamp GOLD 0826-C1AB-93BD-62ED
class FakeRadioSpi final : public platform::ISpiDevice {
public:
    /// The device stamps its transfers with the given clock.
    // uses-cert: stamp GOLD 7143-884F-0AF5-695D
    explicit FakeRadioSpi(const FakeRadioTime& time) noexcept : time_(time) {}

    /// Adds a reply for the next read, repeated count times.
    // uses-cert: stamp GOLD 3F9C-90AD-5FCB-18B3
    void addReply(std::span<const std::uint8_t> reply, std::size_t count = 1)
    {
        script_.insert(script_.end(), count,
                       Bytes(reply.begin(), reply.end()));
    }

    /// Makes every transfer fail after this many more of them.
    // uses-cert: stamp GOLD EAE4-E6E3-8A48-B22F
    void breakBus(std::size_t healthy = 0) noexcept
    {
        healthyUntil_ = transfers_.size() + healthy;
    }

    /// Every transfer, oldest first.
    // uses-cert: stamp GOLD 26E2-A013-7530-2647
    [[nodiscard]] const std::vector<Transfer>& transfers() const noexcept
    {
        return transfers_;
    }

    /// Records the transfer and answers with the next scripted reply.
    // uses-cert: stamp GOLD C3FB-DEA3-6DC2-FFF8
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        transfers_.push_back(
            {Bytes(out.begin(), out.end()), in.size(), time_.nowMs()});
        if (transfers_.size() > healthyUntil_) {
            return std::unexpected(platform::PlatformError::Timeout);
        }
        return platform::byteCount(in.empty() ? 0 : deliver(in));
    }

private:
    /// Copies the reply of this read into the buffer; returns its length.
    // uses-cert: stamp GOLD 7C21-8A77-E0AB-CA0A
    [[nodiscard]] std::size_t deliver(std::span<std::uint8_t> in) const
    {
        if (script_.empty()) {
            return 0;
        }
        const Bytes& reply = script_[std::min(reads(), script_.size()) - 1];
        const std::size_t count = std::min(in.size(), reply.size());
        std::copy_n(reply.begin(), count, in.begin());
        return count;
    }

    /// Transfers so far that asked for bytes.
    // uses-cert: stamp GOLD EE6B-7860-1A34-855E
    [[nodiscard]] std::size_t reads() const
    {
        return static_cast<std::size_t>(std::ranges::count_if(
            transfers_,
            [](const Transfer& each) { return each.wanted != 0; }));
    }

    const FakeRadioTime& time_;
    std::vector<Bytes> script_;
    std::vector<Transfer> transfers_;
    std::size_t healthyUntil_ = std::numeric_limits<std::size_t>::max();
};

}  // namespace radio_test
