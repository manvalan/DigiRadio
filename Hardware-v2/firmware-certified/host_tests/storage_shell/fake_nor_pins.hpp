// uses-cert: stamp-file GOLD 094B-6D38-C190-A37C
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
// uses-cert: stamp GOLD EECC-B490-1A8F-78B1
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
// uses-cert: stamp GOLD B266-F457-AF93-2018
class NorChip {
public:
    /// An erased part.
    // uses-cert: stamp GOLD B28D-3E9D-802B-BC37
    NorChip()
        : memory(static_cast<std::size_t>(
                     storage::kU3FsRegion.length().value()),
                 storage::kErasedByte)
    {
    }

    /// The reply to the byte read at this position of the frame.
    // uses-cert: stamp GOLD 9436-222C-375A-CB4F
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
    // uses-cert: stamp GOLD 74CB-EEF5-BE3C-C16C
    [[nodiscard]] std::uint8_t statusThenSpend()
    {
        const std::uint8_t value = statusValue();
        spendBusyRead();
        return value;
    }

    /// Runs the command of a closed frame.
    // uses-cert: stamp GOLD B827-AC78-FE78-D4BB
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
    // uses-cert: stamp GOLD 620A-5D52-D7A7-8D17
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
    // uses-cert: stamp GOLD BDDF-CA11-92CF-A6E6
    [[nodiscard]] std::uint8_t statusValue() const
    {
        const std::uint8_t enabled = writeEnabled_ ? storage::kWelBit : 0;
        return busy() ? enabled | storage::kWipBit : enabled;
    }

    /// Whether U3 still shows a write in progress.
    // uses-cert: stamp GOLD 1AFA-C4C8-BE57-D91E
    [[nodiscard]] bool busy() const
    {
        return faults.stuckBusy || busyLeft_ > 0;
    }

    /// One busy read is used up.
    // uses-cert: stamp GOLD 08A6-967C-D92D-558D
    void spendBusyRead() { busyLeft_ = busy() ? busyLeft_ - 1 : 0; }

    /// Programs the frame, if writing is enabled.
    // uses-cert: stamp GOLD 72B4-C6B0-8A46-DD54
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
    // uses-cert: stamp GOLD 81A1-E044-E1FA-8002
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
    // uses-cert: stamp GOLD 9FFE-87E9-745D-55C8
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
// uses-cert: stamp GOLD B098-D6F4-A16A-384E
class FakeNorPins final : public storage::IU3ReadPins {
public:
    /// Always takes the pads.
    // uses-cert: stamp GOLD 96D1-F1CE-7FF9-68A3
    [[nodiscard]] platform::PlatformStatus claim() override
    {
        ++claims;
        return {};
    }

    /// A falling edge opens a frame, a rising one runs it.
    // uses-cert: stamp GOLD 35EE-463D-61D6-B54A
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
    // uses-cert: stamp GOLD C1C2-C979-54C5-7EFD
    void driveMiso(core::PinLevel /*level*/) override {}

    /// Not used by the transport.
    // uses-cert: stamp GOLD 82CE-65D3-3A7F-43E6
    void releaseMiso() override {}

    /// Adds a byte to the frame.
    // uses-cert: stamp GOLD 6678-225A-7164-444E
    void clockOut(std::uint8_t byte) override { frame_.push_back(byte); }

    /// The reply byte for the frame so far.
    // uses-cert: stamp GOLD 6AC5-23C9-538D-4BDB
    [[nodiscard]] std::uint8_t clockIn() override
    {
        const std::size_t index =
            std::exchange(replyIndex_, replyIndex_ + 1);
        return chip.reply(frame_, index);
    }

    /// Counts the times the pads were let go.
    // uses-cert: stamp GOLD 7E41-5F06-033A-6D39
    void park() override { ++parks; }

    /// Not used by the transport.
    // uses-cert: stamp GOLD 31AE-F84A-B0FE-A0CF
    void pullMiso(storage::MisoPull /*pull*/) override {}

    /// Not used by the transport.
    // uses-cert: stamp GOLD CA26-59C3-6893-C3B1
    [[nodiscard]] core::PinLevel readMiso() override
    {
        return core::PinLevel::High;
    }

    /// Not used by the transport.
    // uses-cert: stamp GOLD 0DB8-C0B3-EA84-3F4A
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
