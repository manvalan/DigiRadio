// uses-cert: stamp-file GOLD 42CA-BC8A-F7B0-73F7
/// @file
/// Test doubles of a SPI NOR flash and of the time it is waited with.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "platform/byte_count.hpp"
#include "platform/platform_error.hpp"
#include "platform/spi_device.hpp"
#include "storage/jedec_id_constants.hpp"
#include "storage/spi_nor_constants.hpp"
#include "storage/yield.hpp"

namespace storage_test {

/// Bytes of one SPI frame.
using Frame = std::vector<std::uint8_t>;

/// Clock that only moves when a yield moves it.
// uses-cert: stamp GOLD 4933-EE09-9F51-E51E
class FakeTime final : public storage::IClock, public storage::IYield {
public:
    /// Sets the present time.
    // uses-cert: stamp GOLD 1B59-8ACE-11AA-63D8
    void setNow(std::uint32_t ms) noexcept { now_ = ms; }

    /// Present time.
    // uses-cert: stamp GOLD 95C1-EC36-599F-8290
    [[nodiscard]] std::uint32_t nowMs() const override { return now_; }

    /// Counts the yield and lets the time pass.
    // uses-cert: stamp GOLD E09D-8F3E-CAAD-B761
    void yieldFor(std::uint32_t ms) override
    {
        now_ += ms;
        ++yields_;
    }

    /// Yields so far.
    // uses-cert: stamp GOLD 8227-C399-4A11-C860
    [[nodiscard]] std::uint32_t yields() const noexcept { return yields_; }

private:
    std::uint32_t now_ = 0;
    std::uint32_t yields_ = 0;
};

/// Flash that decodes the commands of the driver on a memory, full duplex.
/// After a program or erase it reports WIP for a set number of status
/// reads. It ignores a program or erase without write enable or while busy.
// uses-cert: stamp GOLD FBC0-1E09-7B39-BB12
class FakeSpiNor final : public platform::ISpiDevice {
public:
    /// An erased flash of size bytes that answers with id.
    // uses-cert: stamp GOLD BE99-5950-FF41-3F0F
    FakeSpiNor(std::array<std::uint8_t, storage::kJedecIdBytes> id,
               std::size_t size)
        : id_{id}, memory_(size, storage::kErasedByte)
    {
    }

    /// Status reads that report WIP after each program or erase.
    // uses-cert: stamp GOLD 3A90-2E43-E707-6B10
    void setBusyReads(std::uint32_t reads) noexcept { busyReads_ = reads; }

    /// Makes every frame with this opcode fail with Driver.
    // uses-cert: stamp GOLD 79E3-DA6E-3ADF-9E03
    void failOn(std::uint8_t opcode) noexcept { failing_ = opcode; }

    /// Every frame sent, in order.
    // uses-cert: stamp GOLD D917-4C20-9F5F-D2A6
    [[nodiscard]] const std::vector<Frame>& frames() const noexcept
    {
        return frames_;
    }

    /// Content of the memory.
    // uses-cert: stamp GOLD CE33-402C-DAE7-71FA
    [[nodiscard]] Frame& memory() noexcept { return memory_; }

    /// Records the frame, runs its command and fills the reply.
    // uses-cert: stamp GOLD 8581-4A07-9E93-4021
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        frames_.emplace_back(out.begin(), out.end());
        if (failing_ == out.front()) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        std::ranges::fill(in, storage::kErasedByte);
        answer(out, in);
        modify(out);
        return platform::byteCount(in.size());
    }

private:
    /// Fills the reply of the commands that read.
    // uses-cert: stamp GOLD 5B92-6843-6C6A-F846
    void answer(std::span<const std::uint8_t> out,
                std::span<std::uint8_t> in)
    {
        if (out.front() == storage::kOpReadJedecId) {
            std::ranges::copy(id_, in.begin() + 1);
        } else if (out.front() == storage::kOpReadStatus) {
            in[1] = pending_ > 0 ? storage::kWipBit : 0;
            pending_ -= pending_ > 0 ? 1 : 0;
        } else if (out.front() == storage::kOpReadData) {
            const auto from = addressOf(out);
            for (std::size_t i = storage::kCommandBytes; i < in.size(); ++i) {
                in[i] = memory_.at(from + i - storage::kCommandBytes);
            }
        }
    }

    /// Runs the commands that write.
    // uses-cert: stamp GOLD D2B4-B2E2-E690-7699
    void modify(std::span<const std::uint8_t> out)
    {
        if (out.front() == storage::kOpWriteEnable) {
            enabled_ = true;
            return;
        }
        const bool program = out.front() == storage::kOpPageProgram;
        const bool erase = out.front() == storage::kOpSectorErase;
        if (!(program || erase) || !enabled_ || pending_ > 0) {
            return;
        }
        program ? this->program(out) : this->erase(addressOf(out));
        enabled_ = false;
        pending_ = busyReads_;
    }

    /// NOR program: bits only fall, and the address wraps in its page.
    // uses-cert: stamp GOLD 6C04-F6E4-42FF-AD1F
    void program(std::span<const std::uint8_t> out)
    {
        const auto from = addressOf(out);
        const auto page = from - from % storage::kPageBytes;
        for (std::size_t i = storage::kCommandBytes; i < out.size(); ++i) {
            const auto at = from + i - storage::kCommandBytes;
            memory_.at(page + at % storage::kPageBytes) &= out[i];
        }
    }

    /// Sets the sector of the address to the erased value.
    // uses-cert: stamp GOLD 3745-9958-4B86-9653
    void erase(std::size_t address)
    {
        std::fill_n(memory_.begin() + address, storage::kSectorBytes,
                    storage::kErasedByte);
    }

    /// Address that follows the opcode.
    // uses-cert: stamp GOLD 627C-011B-9D41-F3B2
    [[nodiscard]] static std::size_t addressOf(
        std::span<const std::uint8_t> out)
    {
        std::size_t address = 0;
        for (std::size_t i = 1; i < storage::kCommandBytes; ++i) {
            address = (address << storage::kAddressByteBits) | out[i];
        }
        return address;
    }

    std::array<std::uint8_t, storage::kJedecIdBytes> id_;
    Frame memory_;
    std::vector<Frame> frames_;
    std::uint32_t busyReads_ = 0;
    std::uint32_t pending_ = 0;
    std::optional<std::uint8_t> failing_;
    bool enabled_ = false;
};

}  // namespace storage_test
