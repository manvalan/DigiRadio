// uses-cert: stamp-file GOLD DBA9-B68F-3FA2-C16C
/// @file
/// A NOR flash behind hand-driven pads: it decodes every frame between two
/// edges of CS, as U3 does, and fails on demand.
#pragma once

#include <cstddef>
#include <array>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "storage/flash_ids.hpp"
#include "storage/jedec_id_constants.hpp"
#include "storage/fs_region.hpp"
#include "storage/spi_nor_constants.hpp"
#include "storage/u3_bit_bang.hpp"
#include "storage/write_plan_constants.hpp"

namespace storage_test {

/// Faults the fake can show.
// uses-cert: stamp GOLD 2266-D24A-2C70-CA32
struct NorFaults {
    /// Status reads that still show WIP after a program or an erase.
    int busyReads = 0;
    /// WIP never clears.
    bool stuckBusy = false;
    /// Write enable is ignored, as with a protected part.
    bool ignoreWriteEnable = false;
    /// The power fails after this many bytes of a page program; negative
    /// for never.
    int powerLossAfter = -1;
    /// An erase stops after this many bytes; negative for never.
    int eraseLossAfter = -1;
};

/// The memory and the command logic of a NOR part.
// uses-cert: stamp GOLD FF97-8804-551E-B25D
class NorChip {
public:
    /// An erased part.
    // uses-cert: stamp GOLD 8A6A-8FEE-71A4-2040
    NorChip()
        : memory(static_cast<std::size_t>(
                     storage::kU3FsRegion.length().value()),
                 storage::kErasedByte)
    {
    }

    /// The reply to the byte read at this position of the frame.
    // uses-cert: stamp GOLD 9CC2-235C-75B7-5C75
    [[nodiscard]] std::uint8_t reply(const std::vector<std::uint8_t>& frame,
                                     std::size_t index)
    {
        switch (frame.front()) {
        case storage::kOpReadJedecId:
            return kId[index % kId.size()];
        case storage::kOpReadStatus:
            return statusThenSpend();
        case storage::kOpReadData:
            return memory[addressOf(frame) + index];
        default:
            return 0;
        }
    }

    /// Status register 1; the read uses up one busy read.
    // uses-cert: stamp GOLD 7748-E471-A9AE-48AC
    [[nodiscard]] std::uint8_t statusThenSpend()
    {
        const std::uint8_t value = statusValue();
        spendBusyRead();
        return value;
    }

    /// Runs the command of a closed frame.
    // uses-cert: stamp GOLD 12CA-E27D-FEBB-9272
    void finishFrame(const std::vector<std::uint8_t>& frame)
    {
        switch (frame.front()) {
        case storage::kOpWriteEnable:
            writeEnabled_ = !faults.ignoreWriteEnable;
            break;
        case storage::kOpPageProgram:
            program(frame);
            break;
        case storage::kOpSectorErase:
            erase(addressOf(frame));
            break;
        case storage::kOpReadJedecId:
        case storage::kOpReadStatus:
        case storage::kOpReadData:
            break;
        default:
            ++unknownFrames;
        }
    }

    /// The content of the part.
    std::vector<std::uint8_t> memory;
    /// What goes wrong.
    NorFaults faults;
    /// Frames of a forbidden or unknown opcode.
    int unknownFrames = 0;

private:
    /// The 24-bit address of a frame, most significant byte first.
    // uses-cert: stamp GOLD E0BF-0454-90E7-6AA7
    [[nodiscard]] static std::size_t addressOf(
        const std::vector<std::uint8_t>& frame)
    {
        std::size_t address = 0;
        for (std::size_t i = 1; i < storage::kCommandBytes; ++i) {
            address = (address << storage::kAddressByteBits) | frame[i];
        }
        return address;
    }

    /// Status register 1, with WIP while busy reads are left.
    // uses-cert: stamp GOLD 6FBB-BF0F-644A-5CC1
    [[nodiscard]] std::uint8_t statusValue() const
    {
        const std::uint8_t enabled = writeEnabled_ ? storage::kWelBit : 0;
        return busy() ? enabled | storage::kWipBit : enabled;
    }

    /// Whether U3 still shows a write in progress.
    // uses-cert: stamp GOLD 885C-3207-797D-6C7B
    [[nodiscard]] bool busy() const
    {
        return faults.stuckBusy || busyLeft_ > 0;
    }

    /// One busy read is used up.
    // uses-cert: stamp GOLD E0A7-E95E-EFF7-CB7D
    void spendBusyRead() { busyLeft_ = busy() ? busyLeft_ - 1 : 0; }

    /// Programs the frame, if writing is enabled.
    // uses-cert: stamp GOLD 90A0-D812-6D16-27E9
    void program(const std::vector<std::uint8_t>& frame)
    {
        if (!std::exchange(writeEnabled_, false)) {
            return;
        }
        writePage(addressOf(frame),
                  std::span{frame}.subspan(storage::kCommandBytes));
        busyLeft_ = faults.busyReads;
    }

    /// ANDs the data in, wrapping within its page, up to a power loss.
    // uses-cert: stamp GOLD 0C75-B975-1941-8313
    void writePage(std::size_t start, std::span<const std::uint8_t> data)
    {
        const std::size_t page = start & ~(storage::kPageBytes - 1);
        for (std::size_t i = 0; i < data.size(); ++i) {
            if (static_cast<int>(i) == faults.powerLossAfter) {
                return;
            }
            memory[page + (start + i) % storage::kPageBytes] &= data[i];
        }
    }

    /// Sets the sector to FF, up to a power loss.
    // uses-cert: stamp GOLD 46B2-08CF-6E8A-BCBB
    void erase(std::size_t address)
    {
        if (!std::exchange(writeEnabled_, false)) {
            return;
        }
        const std::size_t sector = address & ~(storage::kSectorBytes - 1);
        const std::size_t count =
            faults.eraseLossAfter < 0
                ? storage::kSectorBytes
                : static_cast<std::size_t>(faults.eraseLossAfter);
        std::fill_n(memory.begin() + sector, count, storage::kErasedByte);
        busyLeft_ = faults.busyReads;
    }

    static constexpr std::array<std::uint8_t, storage::kJedecIdBytes> kId{
        storage::kMakerGigaDevice, storage::kTypeQ, storage::kCapacity128Mbit};

    int busyLeft_ = 0;
    bool writeEnabled_ = false;
};

/// IU3ReadPins in front of a NOR part: it cuts the bytes into frames at the
/// edges of CS, as U3 does.
// uses-cert: stamp GOLD B56D-671B-6237-C31D
class FakeNorPins final : public storage::IU3ReadPins {
public:
    /// Always takes the pads.
    // uses-cert: stamp GOLD DBA4-FC82-98B9-89F3
    [[nodiscard]] platform::PlatformStatus claim() override
    {
        ++claims;
        return {};
    }

    /// A falling edge opens a frame, a rising one runs it.
    // uses-cert: stamp GOLD 2952-027D-7F03-512A
    void setCs(core::PinLevel level) override
    {
        if (level == core::PinLevel::Low) {
            frame_.clear();
            replyIndex_ = 0;
        } else if (!frame_.empty()) {
            chip.finishFrame(frame_);
        }
    }

    /// Not used by the transport.
    // uses-cert: stamp GOLD 1A69-72B8-96E9-FFA5
    void driveMiso(core::PinLevel /*level*/) override {}

    /// Not used by the transport.
    // uses-cert: stamp GOLD 5056-A268-1658-F300
    void releaseMiso() override {}

    /// Adds a byte to the frame.
    // uses-cert: stamp GOLD E12F-D52D-38F3-3160
    void clockOut(std::uint8_t byte) override { frame_.push_back(byte); }

    /// The reply byte for the frame so far.
    // uses-cert: stamp GOLD 82B3-0C00-DBE7-57D6
    [[nodiscard]] std::uint8_t clockIn() override
    {
        const std::size_t index =
            std::exchange(replyIndex_, replyIndex_ + 1);
        return chip.reply(frame_, index);
    }

    /// Counts the times the pads were let go.
    // uses-cert: stamp GOLD 2C4D-3351-CC21-CC05
    void park() override { ++parks; }

    /// Not used by the transport.
    // uses-cert: stamp GOLD C273-3ABE-E12C-36C2
    void pullMiso(storage::MisoPull /*pull*/) override {}

    /// Not used by the transport.
    // uses-cert: stamp GOLD 5115-BEC1-1A5A-5F4C
    [[nodiscard]] core::PinLevel readMiso() override
    {
        return core::PinLevel::High;
    }

    /// Not used by the transport.
    // uses-cert: stamp GOLD 1541-DFA4-263F-E3D2
    void delay(core::Delay<core::us> /*time*/) override {}

    /// The part behind the pads.
    NorChip chip;
    /// Times the pads were taken.
    int claims = 0;
    /// Times the pads were let go.
    int parks = 0;

private:
    std::vector<std::uint8_t> frame_;
    std::size_t replyIndex_ = 0;
};

}  // namespace storage_test
