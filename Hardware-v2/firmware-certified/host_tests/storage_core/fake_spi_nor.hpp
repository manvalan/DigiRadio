// uses-cert: stamp-file GOLD AB04-53CE-D62F-B5BA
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

/// Misbehaviour of the fake flash.
enum class Fault : std::uint8_t {
    /// Behaves as a good part.
    None,
    /// Ignores write enable, so WEL stays 0.
    WriteProtected,
    /// Accepts program and erase but leaves the memory unchanged.
    IgnoreWrites,
    /// Status reads fail once a program or erase has been accepted.
    DeadAfterWrite,
};

/// Write enable latch and the busy time after a program or erase.
// uses-cert: stamp GOLD 2C2F-6DAB-5761-1279
struct WriteState {
    /// Status reads that report WIP after each program or erase.
    std::uint32_t busyReads = 0;
    /// WIP reports still to give.
    std::uint32_t pending = 0;
    /// Writing is enabled.
    bool enabled = false;

    /// Status register 1 as it is now.
    // uses-cert: stamp GOLD 0B4C-1738-8BCD-2748
    [[nodiscard]] std::uint8_t registerValue() const noexcept
    {
        const std::uint8_t busy = pending > 0 ? storage::kWipBit : 0;
        const std::uint8_t latch = enabled ? storage::kWelBit : 0;
        return busy | latch;
    }

    /// Uses up one busy report.
    // uses-cert: stamp GOLD E955-15C1-C3FB-8D0C
    void countPoll() noexcept { pending -= pending > 0 ? 1 : 0; }
};

/// Flash that decodes the commands of the driver on a memory, full duplex.
/// After a program or erase it reports WIP for a set number of status
/// reads. It ignores a program or erase without write enable or while busy.
// uses-cert: stamp GOLD C065-8FB1-CB3B-D897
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
    // uses-cert: stamp GOLD FDFF-E163-2E21-40A7
    void setBusyReads(std::uint32_t reads) noexcept
    {
        state_.busyReads = reads;
    }

    /// Makes every frame with this opcode fail with Driver.
    // uses-cert: stamp GOLD 7C69-6D9F-2477-B5B5
    void failOn(std::uint8_t opcode) noexcept { faults_.failing = opcode; }

    /// Makes the flash misbehave from now on.
    // uses-cert: stamp GOLD B369-EA42-ABA7-A3A8
    void inject(Fault fault) noexcept { faults_.fault = fault; }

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
    // uses-cert: stamp GOLD 5045-A48F-4782-6846
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        frames_.emplace_back(out.begin(), out.end());
        if (faults_.failing == out.front()) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        std::ranges::fill(in, storage::kErasedByte);
        answer(out, in);
        modify(out);
        return platform::byteCount(in.size());
    }

private:
    /// Fills the reply of the commands that read.
    // uses-cert: stamp GOLD A132-6E20-6684-661E
    void answer(std::span<const std::uint8_t> out,
                std::span<std::uint8_t> in)
    {
        if (out.front() == storage::kOpReadJedecId) {
            std::ranges::copy(id_, in.begin() + 1);
        } else if (out.front() == storage::kOpReadStatus) {
            in[1] = state_.registerValue();
            state_.countPoll();
        } else if (out.front() == storage::kOpReadData) {
            const auto from = addressOf(out);
            for (std::size_t i = storage::kCommandBytes; i < in.size(); ++i) {
                in[i] = memory_.at(from + i - storage::kCommandBytes);
            }
        }
    }

    /// Runs the commands that write.
    // uses-cert: stamp GOLD 59F5-D63E-35ED-9A06
    void modify(std::span<const std::uint8_t> out)
    {
        if (out.front() == storage::kOpWriteEnable) {
            state_.enabled = faults_.fault != Fault::WriteProtected;
            return;
        }
        const bool program = out.front() == storage::kOpPageProgram;
        const bool erase = out.front() == storage::kOpSectorErase;
        if (!(program || erase) || !state_.enabled || state_.pending > 0) {
            return;
        }
        apply(out);
        if (faults_.fault == Fault::DeadAfterWrite) {
            faults_.failing = storage::kOpReadStatus;
        }
        state_.enabled = false;
        state_.pending = state_.busyReads;
    }

    /// Changes the memory as the program or erase asks, unless ignored.
    // uses-cert: stamp GOLD 7412-C799-721F-FCC6
    void apply(std::span<const std::uint8_t> out)
    {
        if (faults_.fault == Fault::IgnoreWrites) {
            return;
        }
        if (out.front() == storage::kOpPageProgram) {
            program(out);
            return;
        }
        std::fill_n(memory_.begin() + addressOf(out), storage::kSectorBytes,
                    storage::kErasedByte);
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

    /// Faults that a test asks for.
    // uses-cert: stamp GOLD 8F58-A2EC-CFE7-AE86
    struct Faults {
        /// Opcode whose frames fail.
        std::optional<std::uint8_t> failing;
        /// Way in which the flash misbehaves.
        Fault fault = Fault::None;
    };

    std::array<std::uint8_t, storage::kJedecIdBytes> id_;
    Frame memory_;
    std::vector<Frame> frames_;
    WriteState state_;
    Faults faults_;
};

}  // namespace storage_test
