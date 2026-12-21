// uses-cert: stamp-file GOLD 6D15-91C4-2AE4-59E7
/// @file
/// Test double of the radio SPI device: a scripted sequence of replies and a
/// record of every transfer.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "fake_radio_time.hpp"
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
// uses-cert: stamp GOLD D676-26E0-3E73-100D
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

    /// Makes every transfer fail from now on.
    // uses-cert: stamp GOLD 8FFF-C454-2849-CBC9
    void breakBus() noexcept { broken_ = true; }

    /// Every transfer, oldest first.
    // uses-cert: stamp GOLD 26E2-A013-7530-2647
    [[nodiscard]] const std::vector<Transfer>& transfers() const noexcept
    {
        return transfers_;
    }

    /// Records the transfer and answers with the next scripted reply.
    // uses-cert: stamp GOLD 7EAD-84BB-BE37-DE82
    [[nodiscard]] platform::PlatformResult<std::size_t> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        transfers_.push_back(
            {Bytes(out.begin(), out.end()), in.size(), time_.nowMs()});
        if (broken_) {
            return std::unexpected(platform::PlatformError::Timeout);
        }
        return in.empty() ? 0 : deliver(in);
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
    bool broken_ = false;
};

}  // namespace radio_test
