// uses-cert: stamp-file GOLD E1E7-BF3B-505D-263E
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
// uses-cert: stamp GOLD 1C5B-C5CC-5AC3-DCD0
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
// uses-cert: stamp GOLD 773A-D3E9-685A-516B
class JournalDelay final : public radio::IDelay {
public:
    /// Both must outlive the delay.
    // uses-cert: stamp GOLD 8840-1D45-620F-D160
    JournalDelay(FakeRadioTime& time, Journal& journal) noexcept
        : time_(time), journal_(journal)
    {
    }

    /// Runs hook at every later wait; an empty one stops.
    // uses-cert: stamp GOLD C67E-AEBE-11D6-0FFA
    void duringWait(std::function<void()> hook) { hook_ = std::move(hook); }

    /// Writes the wait down and moves the clock.
    // uses-cert: stamp GOLD E634-41E6-B1AF-1608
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
// uses-cert: stamp GOLD 4456-C9FC-AA51-0B4D
class JournalPin final : public platform::IGpioPin {
public:
    /// The journal must outlive the pin.
    // uses-cert: stamp GOLD 6BCF-6302-C52A-4830
    explicit JournalPin(Journal& journal) noexcept : journal_(journal) {}

    /// Makes every write fail.
    // uses-cert: stamp GOLD 1840-F583-68D7-1A9F
    void breakPin() noexcept { broken_ = true; }

    /// Writes the level down.
    // uses-cert: stamp GOLD 54B0-4595-0C61-741C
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
    // uses-cert: stamp GOLD CEC4-D49E-666A-2E17
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        return core::PinLevel::Low;
    }

    /// The boot never releases the line.
    // uses-cert: stamp GOLD 454D-3B1E-5C8A-72D9
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override
    {
        return {};
    }

private:
    Journal& journal_;
    bool broken_ = false;
};

/// What a test makes the fake chip do.
// uses-cert: stamp GOLD 3EC8-ECC2-6FA6-226B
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
    /// IBIAS_RUN that stops the oscillator: BOOT after a POWER_UP with it
    /// is answered with ERR_CMD.
    std::optional<std::uint8_t> stallingRunBias;

    /// True when the chip answers the last command with ERR_CMD.
    // uses-cert: stamp GOLD DB4F-F117-71F9-41DB
    [[nodiscard]] bool refuses(
        std::uint8_t last,
        const std::vector<std::uint8_t>& powerUp) const noexcept
    {
        const bool stalled = last == kSeenBoot &&
                             powerUp.size() > kPowerUpRunBiasAt &&
                             powerUp[kPowerUpRunBiasAt] == stallingRunBias;
        return last == refused || stalled;
    }
};

/// Chip that answers according to the last command written to it.
// uses-cert: stamp GOLD 0F34-EADF-D81A-9711
class BootChip final : public platform::ISpiDevice {
public:
    /// Both must outlive the chip.
    // uses-cert: stamp GOLD 28CF-4090-AAF5-BA54
    BootChip(FakeRadioTime& time, Journal& journal) noexcept
        : time_(time), journal_(journal)
    {
    }

    /// Behaviour of the chip, for the test to change.
    // uses-cert: stamp GOLD CA0A-85D9-8F7F-78C5
    [[nodiscard]] ChipScript& script() noexcept { return script_; }

    /// Bytes of the last POWER_UP.
    // uses-cert: stamp GOLD 7373-0E75-4656-6568
    [[nodiscard]] const std::vector<std::uint8_t>& powerUpSent() const noexcept
    {
        return powerUp_;
    }

    /// Bytes of the host load transfers, oldest first.
    // uses-cert: stamp GOLD 6CBE-157F-D162-BF67
    [[nodiscard]] const std::vector<std::vector<std::uint8_t>>& loads()
        const noexcept
    {
        return loads_;
    }

    /// Takes a command, or answers a read.
    // uses-cert: stamp GOLD E366-3538-48D0-412C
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
    // uses-cert: stamp GOLD B459-7367-210E-70F1
    void take(std::span<const std::uint8_t> out)
    {
        last_ = out.front();
        journal_.push_back({Step::Command, last_});
        keep(out);
        script_.mute = script_.mute || last_ == script_.muteFrom;
        spendTime();
    }

    // uses-cert: stamp GOLD 6C6D-87CD-BB57-7C13
    void keep(std::span<const std::uint8_t> out)
    {
        if (last_ == kSeenHostLoad) {
            loads_.emplace_back(out.begin(), out.end());
        }
        if (last_ == kSeenPowerUp) {
            powerUp_.assign(out.begin(), out.end());
        }
    }

    // uses-cert: stamp GOLD 49D3-FA35-FCB4-4540
    void spendTime()
    {
        const std::uint32_t busy = last_ == kSeenBoot ? script_.bootMs : 0;
        readyAt_ = time_.nowMs() + busy;
        time_.waitMs(script_.writeMs);
    }

    // uses-cert: stamp GOLD C7D3-2D72-0F3C-377E
    [[nodiscard]] std::uint8_t status() const
    {
        if (script_.mute) {
            return kChipDead;
        }
        if (time_.nowMs() < readyAt_) {
            return kChipBusy;
        }
        return script_.refuses(last_, powerUp_) ? kChipRefuses : kChipReady;
    }

    // uses-cert: stamp GOLD A72A-9C41-909E-5EEB
    void answer(std::span<std::uint8_t> in) const
    {
        std::ranges::fill(in, script_.mute ? kChipDead : std::uint8_t{0});
        in[1] = status();
        if (!script_.mute) {
            describe(in);
        }
    }

    // uses-cert: stamp GOLD 5595-E0C5-EB02-BA17
    void describe(std::span<std::uint8_t> in) const noexcept
    {
        if (in.size() > kRawPartHighAt) {
            describePart(in);
        } else if (in.size() > kRawImageAt) {
            in[kRawImageAt] = script_.image;
        }
    }

    // uses-cert: stamp GOLD 98CD-4832-D4FD-03BF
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
// uses-cert: stamp GOLD 01CA-F4B1-B000-4104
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
// uses-cert: stamp GOLD 3DA2-1CF7-652E-D675
class FakeImage final : public radio::IImageSource {
public:
    /// An image of this many patterned bytes.
    // uses-cert: stamp GOLD 6918-D515-2A92-AF3C
    explicit FakeImage(std::size_t size) : bytes_(size)
    {
        for (std::size_t i = 0; i < size; ++i) {
            bytes_[i] = static_cast<std::uint8_t>(i * kByteStep);
        }
    }

    /// Makes the expected CRC differ from the bytes.
    // uses-cert: stamp GOLD 4A5A-55C7-F0A6-4735
    void corrupt() noexcept { crcError_ = 1; }

    /// Makes the image read short.
    // uses-cert: stamp GOLD 06CF-C0B6-A19C-C4D0
    void breakReads() noexcept { unreadable_ = true; }

    /// Bytes of the image.
    // uses-cert: stamp GOLD 6604-BBE3-37D3-7603
    [[nodiscard]] core::Size<core::bytes> size() const noexcept override
    {
        return sizeOf(bytes_.size());
    }

    /// Copies from the image, or nothing when broken.
    // uses-cert: stamp GOLD 3B0E-A1C9-DA3A-1182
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
    // uses-cert: stamp GOLD 581B-7C09-E0A6-8D0A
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
// uses-cert: stamp GOLD 6FC2-D426-D3F5-0E0C
struct Bench {
    /// Fake clock.
    FakeRadioTime time;
    /// What the boot did.
    Journal journal;
    /// Fake chip.
    BootChip chip{time, journal};
};

/// The lines of the chip and the transport over them.
// uses-cert: stamp GOLD 6586-E6FB-30B4-0A6D
struct Wires {
    /// Wires the fake chip of a bench.
    // uses-cert: stamp GOLD 723A-D8A7-FE18-F60E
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
// uses-cert: stamp GOLD 5AB8-32EE-57A1-881B
struct Images {
    /// ROM patch.
    FakeImage patch{kPatchSize};
    /// FM application.
    FakeImage fm{kFmSize};
    /// DAB application.
    FakeImage dab{kDabSize};
};

}  // namespace radio_test
