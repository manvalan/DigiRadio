// uses-cert: stamp-file GOLD 3EF5-6EE6-1CB2-09A4
/// @file
/// Test doubles of the boot: a chip that answers by the last command, the
/// RSTB line, the delay, an image, all writing one journal.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "store_test_values.hpp"
#include "boot_test_constants.hpp"
#include "fake_radio_time.hpp"
#include "platform/byte_count.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/spi_device.hpp"
#include "radio/image_crc32.hpp"
#include "radio/boot_parts.hpp"
#include "radio/image_source.hpp"

namespace radio_test {

/// What happened: a level on RSTB, a wait, or a command to the chip.
enum class Step : std::uint8_t { Rstb, Wait, Command };

/// One entry of the journal.
// uses-cert: stamp GOLD 9B61-5F15-D271-8760
struct Event {
    /// Kind of the entry.
    Step step;
    /// Level, milliseconds or opcode.
    std::uint32_t value;
    /// Same kind and value.
    bool operator==(const Event&) const = default;
};

/// Everything the boot did, oldest first.
using Journal = std::vector<Event>;

/// Delay that writes the journal and moves the fake clock.
// uses-cert: stamp GOLD CEC1-9D4C-BA5E-7C61
class JournalDelay final : public radio::IDelay {
public:
    /// Both must outlive the delay.
    // uses-cert: stamp GOLD 2F58-D682-28CC-71EA
    JournalDelay(FakeRadioTime& time, Journal& journal) noexcept
        : time_(time), journal_(journal)
    {
    }

    /// Runs hook at every later wait; an empty one stops.
    // uses-cert: stamp GOLD D16D-C9CB-5A96-7F6F
    void duringWait(std::function<void()> hook) { hook_ = std::move(hook); }

    /// Writes the wait down and moves the clock.
    // uses-cert: stamp GOLD 61A9-B982-836C-CED2
    void wait(core::Delay<core::ms> duration) override
    {
        const auto ms = static_cast<std::uint32_t>(duration.value());
        journal_.push_back({Step::Wait, ms});
        time_.waitMs(ms);
        if (hook_) {
            hook_();
        }
    }

private:
    FakeRadioTime& time_;
    Journal& journal_;
    std::function<void()> hook_;
};

/// RSTB line that writes the journal.
// uses-cert: stamp GOLD F4D6-6072-A11F-4E52
class JournalPin final : public platform::IGpioPin {
public:
    /// The journal must outlive the pin.
    // uses-cert: stamp GOLD 2C72-D81D-A5A6-2BDA
    explicit JournalPin(Journal& journal) noexcept : journal_(journal) {}

    /// Makes every write fail.
    // uses-cert: stamp GOLD 9EE3-5F6B-A86F-A7FD
    void breakPin() noexcept { broken_ = true; }

    /// Writes the level down.
    // uses-cert: stamp GOLD BA58-6E69-2A0B-2BBF
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override
    {
        journal_.push_back(
            {Step::Rstb, static_cast<std::uint32_t>(level)});
        if (broken_) {
            return std::unexpected(platform::PlatformError::Timeout);
        }
        return {};
    }

    /// Always low: the boot never reads it.
    // uses-cert: stamp GOLD ED5E-CDA6-AE74-1417
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        return core::PinLevel::Low;
    }

    /// The boot never releases the line.
    // uses-cert: stamp GOLD 3654-B8C2-84DD-5FE8
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override
    {
        return {};
    }

private:
    Journal& journal_;
    bool broken_ = false;
};

/// What a test makes the fake chip do.
// uses-cert: stamp GOLD 0BB3-1D66-3152-976F
struct ChipScript {
    /// Opcode answered with ERR_CMD.
    std::optional<std::uint8_t> refused;
    /// IMAGE value of GET_SYS_STATE.
    std::uint8_t image = kRunsFm;
    /// Time the chip stays busy after BOOT.
    std::uint32_t bootMs = 0;
    /// Time every write takes.
    std::uint32_t writeMs = 0;
    /// Reads only ones.
    bool mute = false;
    /// Reads only ones once this opcode was written.
    std::optional<std::uint8_t> muteFrom;
};

/// Chip that answers according to the last command written to it.
// uses-cert: stamp GOLD C17E-9934-7860-C126
class BootChip final : public platform::ISpiDevice {
public:
    /// Both must outlive the chip.
    // uses-cert: stamp GOLD BA58-3A3E-C9F1-1A93
    BootChip(FakeRadioTime& time, Journal& journal) noexcept
        : time_(time), journal_(journal)
    {
    }

    /// Behaviour of the chip, for the test to change.
    // uses-cert: stamp GOLD 7B42-82D4-A983-41EF
    [[nodiscard]] ChipScript& script() noexcept { return script_; }

    /// Bytes of the last POWER_UP.
    // uses-cert: stamp GOLD 37EE-D139-F179-9DE4
    [[nodiscard]] const std::vector<std::uint8_t>& powerUpSent() const noexcept
    {
        return powerUp_;
    }

    /// Bytes of the host load transfers, oldest first.
    // uses-cert: stamp GOLD D65A-D359-91AF-1380
    [[nodiscard]] const std::vector<std::vector<std::uint8_t>>& loads()
        const noexcept
    {
        return loads_;
    }

    /// Takes a command, or answers a read.
    // uses-cert: stamp GOLD 27F7-B007-63BF-6632
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        if (in.empty()) {
            take(out);
            return platform::byteCount(0);
        }
        answer(in);
        return platform::byteCount(in.size());
    }

private:
    // uses-cert: stamp GOLD 5CD1-CE07-5D0F-8661
    void take(std::span<const std::uint8_t> out)
    {
        last_ = out.front();
        journal_.push_back({Step::Command, last_});
        keep(out);
        script_.mute = script_.mute || last_ == script_.muteFrom;
        spendTime();
    }

    // uses-cert: stamp GOLD 44EB-F91A-F86D-9540
    void keep(std::span<const std::uint8_t> out)
    {
        if (last_ == kSeenHostLoad) {
            loads_.emplace_back(out.begin(), out.end());
        }
        if (last_ == kSeenPowerUp) {
            powerUp_.assign(out.begin(), out.end());
        }
    }

    // uses-cert: stamp GOLD 0E4E-B358-609F-70D2
    void spendTime()
    {
        const std::uint32_t busy = last_ == kSeenBoot ? script_.bootMs : 0;
        readyAt_ = time_.nowMs() + busy;
        time_.waitMs(script_.writeMs);
    }

    // uses-cert: stamp GOLD E7A1-3FF0-87BD-5CC2
    [[nodiscard]] std::uint8_t status() const
    {
        if (script_.mute) {
            return kChipDead;
        }
        if (time_.nowMs() < readyAt_) {
            return kChipBusy;
        }
        return last_ == script_.refused ? kChipRefuses : kChipReady;
    }

    // uses-cert: stamp GOLD 75D9-7372-6152-EB84
    void answer(std::span<std::uint8_t> in) const
    {
        std::ranges::fill(in, script_.mute ? kChipDead : std::uint8_t{0});
        in[1] = status();
        if (!script_.mute) {
            describe(in);
        }
    }

    // uses-cert: stamp GOLD FF93-5B26-3932-DD26
    void describe(std::span<std::uint8_t> in) const noexcept
    {
        if (in.size() > kRawPartHighAt) {
            describePart(in);
        } else if (in.size() > kRawImageAt) {
            in[kRawImageAt] = script_.image;
        }
    }

    // uses-cert: stamp GOLD 1E2E-FED1-60FD-3864
    static void describePart(std::span<std::uint8_t> in) noexcept
    {
        in[kRawRevisionAt] = kChipRevision;
        in[kRawRomIdAt] = kRomId;
        in[kRawPartLowAt] = kPartLow;
        in[kRawPartHighAt] = kPartHigh;
    }

    FakeRadioTime& time_;
    Journal& journal_;
    ChipScript script_;
    std::vector<std::vector<std::uint8_t>> loads_;
    std::vector<std::uint8_t> powerUp_;
    std::uint64_t readyAt_ = 0;
    std::uint8_t last_ = 0;
};

/// How long each transfer is.
// uses-cert: stamp GOLD E1EF-2339-76CE-A3EF
inline std::vector<std::size_t> sizesOf(
    const std::vector<std::vector<std::uint8_t>>& transfers)
{
    std::vector<std::size_t> sizes;
    for (const auto& each : transfers) {
        sizes.push_back(each.size());
    }
    return sizes;
}

/// Synthetic image in RAM with its true CRC.
// uses-cert: stamp GOLD 38DD-4F51-8788-CF92
class FakeImage final : public radio::IImageSource {
public:
    /// An image of this many patterned bytes.
    // uses-cert: stamp GOLD 6D1B-655F-B37F-016D
    explicit FakeImage(std::size_t size) : bytes_(size)
    {
        for (std::size_t i = 0; i < size; ++i) {
            bytes_[i] = static_cast<std::uint8_t>(i * kByteStep);
        }
    }

    /// Makes the expected CRC differ from the bytes.
    // uses-cert: stamp GOLD EE40-0DB9-E8F6-1558
    void corrupt() noexcept { crcError_ = 1; }

    /// Makes the image read short.
    // uses-cert: stamp GOLD AB58-C193-499C-78C1
    void breakReads() noexcept { unreadable_ = true; }

    /// Bytes of the image.
    // uses-cert: stamp GOLD 8FDE-2692-D99B-939F
    [[nodiscard]] core::Size<core::bytes> size() const noexcept override
    {
        return sizeOf(bytes_.size());
    }

    /// Copies from the image, or nothing when broken.
    // uses-cert: stamp GOLD 3752-236D-622D-5706
    [[nodiscard]] radio::RadioResult<std::size_t> read(
        radio::ImageOffset offset,
        std::span<std::uint8_t> out) const override
    {
        if (unreadable_) {
            return std::size_t{0};
        }
        const std::size_t from = std::min(
            static_cast<std::size_t>(offset.fromOrigin().value()),
            bytes_.size());
        const std::size_t count = std::min(out.size(), bytes_.size() - from);
        std::ranges::copy(std::span(bytes_).subspan(from, count),
                          out.begin());
        return count;
    }

    /// CRC of the bytes, off by one when corrupt.
    // uses-cert: stamp GOLD 40B5-33AC-6610-E4C5
    [[nodiscard]] core::Crc32 expectedCrc() const noexcept override
    {
        radio::Crc32Accumulator crc;
        crc.update(bytes_);
        return crcOf(crc.value().value() + crcError_);
    }

private:
    std::vector<std::uint8_t> bytes_;
    std::uint32_t crcError_ = 0;
    bool unreadable_ = false;
};

/// The fake clock, the journal and the chip that uses both.
// uses-cert: stamp GOLD 0F48-CE5D-0975-A0F8
struct Bench {
    /// Fake clock.
    FakeRadioTime time;
    /// What the boot did.
    Journal journal;
    /// Fake chip.
    BootChip chip{time, journal};
};

/// The lines of the chip and the transport over them.
// uses-cert: stamp GOLD 30D1-9E3D-FAEF-5911
struct Wires {
    /// Wires the fake chip of a bench.
    // uses-cert: stamp GOLD DE4F-CA84-D753-B099
    explicit Wires(Bench& bench) noexcept
        : pin(bench.journal),
          delay(bench.time, bench.journal),
          waiter(bench.chip, bench.time, bench.time, nullptr),
          transport(bench.chip, waiter)
    {
    }

    /// RSTB.
    JournalPin pin;
    /// Delay of the boot.
    JournalDelay delay;
    /// CTS wait.
    radio::CtsWaiter waiter;
    /// Commands.
    radio::SiTransport transport;
};

/// The three synthetic images.
// uses-cert: stamp GOLD 42E9-3879-CF4D-70F4
struct Images {
    /// ROM patch.
    FakeImage patch{kPatchSize};
    /// FM application.
    FakeImage fm{kFmSize};
    /// DAB application.
    FakeImage dab{kDabSize};
};

}  // namespace radio_test
