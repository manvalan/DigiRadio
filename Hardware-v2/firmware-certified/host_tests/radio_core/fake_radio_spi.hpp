// uses-cert: stamp-file GOLD 2394-37BB-1515-B0FB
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
// uses-cert: stamp GOLD BA0A-5C1B-DA3B-7A37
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
// uses-cert: stamp GOLD 4FF5-DFEF-A6F6-BD0C
class FakeRadioSpi final : public platform::ISpiDevice {
public:
    /// The device stamps its transfers with the given clock.
    // uses-cert: stamp GOLD 44FE-A783-D122-B42A
    explicit FakeRadioSpi(const FakeRadioTime& time) noexcept : time_(time) {}

    /// Adds a reply for the next read, repeated count times.
    // uses-cert: stamp GOLD FA1E-1394-281D-41E1
    void addReply(std::span<const std::uint8_t> reply, std::size_t count = 1)
    {
        script_.insert(script_.end(), count,
                       Bytes(reply.begin(), reply.end()));
    }

    /// Makes every transfer fail after this many more of them.
    // uses-cert: stamp GOLD DE56-3174-2B2C-9ECE
    void breakBus(std::size_t healthy = 0) noexcept
    {
        healthyUntil_ = transfers_.size() + healthy;
    }

    /// Every transfer, oldest first.
    // uses-cert: stamp GOLD D0B2-7BA4-6CC9-3687
    [[nodiscard]] const std::vector<Transfer>& transfers() const noexcept
    {
        return transfers_;
    }

    /// Records the transfer and answers with the next scripted reply.
    // uses-cert: stamp GOLD F5AB-9B0A-BAB6-A2DC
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
    // uses-cert: stamp GOLD B58B-FD63-7D01-3063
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
    // uses-cert: stamp GOLD 6F91-D159-1673-B91D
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
