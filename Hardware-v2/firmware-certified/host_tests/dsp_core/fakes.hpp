// uses-cert: stamp-file GOLD 2381-EB52-33B1-6BEB
/// @file
/// In-memory fakes of the ADAU1452 ports. Pins, delay and bus write into one
/// shared log, so a test can check the order across all of them.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <expected>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsp/adau_bus.hpp"
#include "dsp/analog_power.hpp"
#include "dsp/board_options.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_clock.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_pins.hpp"

namespace dsp::fakes {

/// Calls made on the fakes, in order, written as "component.method".
using CallLog = std::vector<std::string>;

/// One write seen by the fake bus.
// uses-cert: stamp GOLD C38E-B1C9-8774-1074
struct BusWrite {
    /// Register or memory address.
    std::uint16_t address;
    /// Data bytes, in wire order.
    std::vector<std::uint8_t> data;
};

/// Bus that records writes and reads them back like a memory, keyed by the
/// start address. A safeload trigger moves the data slots to their cells. It
/// can force a value, corrupt a read or fail once.
// uses-cert: stamp GOLD 0217-FBA8-BA91-BC49
class FakeAdauBus : public IAdauBus {
public:
    /// Binds the bus to the shared call log.
    // uses-cert: stamp GOLD ED3F-BDCD-B551-E033
    explicit FakeAdauBus(CallLog& log) noexcept : log_(log) {}

    /// Makes the transfer with this ordinal (from 1) fail, and another one
    /// too when asked.
    // uses-cert: stamp GOLD 7ED1-EA8C-F489-648F
    void failOnCall(std::size_t ordinal, std::size_t another = 0) noexcept
    {
        failAt_ = {ordinal, another};
    }

    /// Makes reads of the address differ from what the memory holds.
    // uses-cert: stamp GOLD C8CE-85F9-68BB-16CA
    void corrupt(std::uint16_t address) noexcept { corrupted_ = address; }

    /// Forces the bytes a read of the address returns, whatever is written
    /// there. Addresses neither served nor written read as zero.
    // uses-cert: stamp GOLD 0D72-462E-181A-D740
    void serve(std::uint16_t address, std::vector<std::uint8_t> bytes)
    {
        served_[address] = std::move(bytes);
    }

    /// Puts bytes in the memory, where a later safeload may replace them.
    // uses-cert: stamp GOLD C776-7E22-38C1-1D2F
    void preload(std::uint16_t address, std::vector<std::uint8_t> bytes)
    {
        memory_[address] = std::move(bytes);
    }

    /// Records one write.
    // uses-cert: stamp GOLD 613C-4E6F-BF43-62FF
    std::expected<void, DspError> write(
        std::uint16_t address, std::span<const std::uint8_t> data) override
    {
        log_.emplace_back("bus.write");
        writes_.push_back({address, {data.begin(), data.end()}});
        memory_[address] = writes_.back().data;
        const auto done = outcome();
        if (done && address == kSafeloadCount) {
            latch();
        }
        return done;
    }

    /// Copies the bytes of the address into the buffer.
    // uses-cert: stamp GOLD 8A49-CDB9-7932-0737
    std::expected<void, DspError> read(
        std::uint16_t address, std::span<std::uint8_t> out) override
    {
        log_.emplace_back("bus.read");
        const auto& bytes = contents(address);
        std::copy_n(bytes.begin(), std::min(bytes.size(), out.size()),
                    out.begin());
        if (address == corrupted_ && !out.empty()) {
            out.front() = static_cast<std::uint8_t>(~out.front());
        }
        return outcome();
    }

    /// Every write so far.
    // uses-cert: stamp GOLD A7D7-7E68-BE25-FD42
    [[nodiscard]] const std::vector<BusWrite>& writes() const noexcept
    {
        return writes_;
    }

private:
    /// Value of the four bytes of a safeload register.
    // uses-cert: stamp GOLD B2BC-7468-7A6F-BF40
    std::uint32_t registerWord(std::uint16_t address)
    {
        std::uint32_t value = 0;
        for (const std::uint8_t byte : memory_[address]) {
            value = (value << kByteBits) | byte;
        }
        return value;
    }

    /// Carries out the safeload just triggered.
    // uses-cert: stamp GOLD 569C-8074-B4AA-CF5B
    void latch()
    {
        const auto target = registerWord(kSafeloadTarget);
        const auto count = registerWord(kSafeloadCount);
        for (std::uint32_t slot = 0; slot < count; ++slot) {
            memory_[static_cast<std::uint16_t>(target + slot)] =
                memory_[static_cast<std::uint16_t>(
                    kSafeloadData + slot)];
        }
    }

    // uses-cert: stamp GOLD 8FAA-A9B9-C926-7CDE
    const std::vector<std::uint8_t>& contents(std::uint16_t address)
    {
        const auto forced = served_.find(address);
        return forced != served_.end() ? forced->second : memory_[address];
    }

    // uses-cert: stamp GOLD FFB6-AA4C-C284-876A
    std::expected<void, DspError> outcome()
    {
        if (std::ranges::count(failAt_, ++calls_) > 0) {
            return std::unexpected(DspError::Spi);
        }
        return {};
    }

    CallLog& log_;
    std::vector<BusWrite> writes_;
    std::map<std::uint16_t, std::vector<std::uint8_t>> memory_;
    std::map<std::uint16_t, std::vector<std::uint8_t>> served_;
    std::optional<std::uint16_t> corrupted_;
    std::size_t calls_ = 0;
    std::array<std::size_t, 2> failAt_{};
};

/// Bus whose core takes time to start: each read of CORE_STATUS takes the
/// next word of the script, and the last word then stays.
// uses-cert: stamp GOLD 64AB-F151-BC3E-0B90
class ScriptedCoreBus : public FakeAdauBus {
public:
    using FakeAdauBus::FakeAdauBus;

    /// Answers the next reads of CORE_STATUS with these words, in turn.
    // uses-cert: stamp GOLD 23B7-C9EA-D786-506D
    void serveCoreInTurn(std::span<const std::uint16_t> words)
    {
        script_.assign(words.begin(), words.end());
    }

    /// Reads, after taking the next word of the script for CORE_STATUS.
    // uses-cert: stamp GOLD A65F-115D-B6E6-3E62
    std::expected<void, DspError> read(
        std::uint16_t address, std::span<std::uint8_t> out) override
    {
        if (address == kRegCoreStatus && !script_.empty()) {
            const std::uint16_t word = script_.front();
            serve(address,
                  {static_cast<std::uint8_t>(word >> kByteBits),
                   static_cast<std::uint8_t>(word & kByteMask)});
            script_.pop_front();
        }
        return FakeAdauBus::read(address, out);
    }

private:
    std::deque<std::uint16_t> script_;
};

/// Reset and SELFBOOT pins that record the call order.
// uses-cert: stamp GOLD 8103-BE5B-1780-5B41
class FakeDspPins : public IDspPins {
public:
    /// Binds the pins to the shared call log.
    // uses-cert: stamp GOLD 77ED-D14A-B5DC-3F44
    explicit FakeDspPins(CallLog& log) noexcept : log_(log) {}

    /// Makes the action with this log name fail.
    // uses-cert: stamp GOLD 4D3A-4D1D-366D-E105
    void failOn(std::string_view action) { failing_ = action; }

    /// Records the reset being held.
    // uses-cert: stamp GOLD 114D-D1B2-9A3F-90BF
    std::expected<void, DspError> holdReset() override
    {
        return act("pins.holdReset");
    }

    /// Records the reset being released.
    // uses-cert: stamp GOLD B4A8-33F0-8EBF-C36E
    std::expected<void, DspError> releaseReset() override
    {
        return act("pins.releaseReset");
    }

    /// Records SELFBOOT being released.
    // uses-cert: stamp GOLD F37A-26F2-771B-A060
    std::expected<void, DspError> releaseSelfBoot() override
    {
        return act("pins.releaseSelfBoot");
    }

    /// Records both lines being released.
    // uses-cert: stamp GOLD 3437-67D0-C6BC-2652
    std::expected<void, DspError> releaseAll() override
    {
        return act("pins.releaseAll");
    }

    /// Records SELFBOOT being held low.
    // uses-cert: stamp GOLD A2D0-CD1C-FB6A-8B3A
    std::expected<void, DspError> holdSelfBootLow() override
    {
        return act("pins.holdSelfBootLow");
    }

private:
    // uses-cert: stamp GOLD 839E-11C5-C13F-BBF7
    std::expected<void, DspError> act(std::string_view action)
    {
        log_.emplace_back(action);
        if (action == failing_) {
            return std::unexpected(DspError::Spi);
        }
        return {};
    }

    CallLog& log_;
    std::string failing_;
};

/// Delay that records each wait with its length, without waiting.
// uses-cert: stamp GOLD A027-E928-0499-FCC5
class FakeDelay : public IDspDelay {
public:
    /// Binds the delay to the shared call log.
    // uses-cert: stamp GOLD 6B2C-3038-B0EE-F7B3
    explicit FakeDelay(CallLog& log) noexcept : log_(log) {}

    /// Records one wait; no time passes.
    // uses-cert: stamp GOLD C44E-E54E-0D18-F091
    void waitMs(std::uint32_t milliseconds) override
    {
        log_.push_back("delay.wait " + std::to_string(milliseconds));
    }

    /// Records one short wait in microseconds; no time passes.
    // uses-cert: stamp GOLD 1563-26B7-FA0E-1D1F
    void wait(core::Delay<core::us> time) override
    {
        log_.push_back("delay.wait_us " + std::to_string(time.value()));
    }

private:
    CallLog& log_;
};

/// Analog supply that is on until a test switches it off.
// uses-cert: stamp GOLD F581-540E-D0E7-6B12
class FakeAnalogPower : public IAnalogPower {
public:
    /// Models the supply going away once this many calls were made.
    // uses-cert: stamp GOLD 3768-645F-448E-7335
    void dropWhenLogReaches(const CallLog& log, std::size_t size) noexcept
    {
        log_ = &log;
        limit_ = size;
    }

    /// Models a board whose analog supply is off.
    // uses-cert: stamp GOLD C908-3EAE-1DC3-FBEB
    void switchOff() noexcept { on_ = false; }

    /// Models the supply coming on.
    // uses-cert: stamp GOLD 1F94-63B4-D995-2168
    void switchOn() noexcept
    {
        on_ = true;
        log_ = nullptr;
    }

    /// State of the supply.
    // uses-cert: stamp GOLD CC1A-104A-67B2-4CD4
    [[nodiscard]] bool analogOn() const override
    {
        return on_ && (log_ == nullptr || log_->size() < limit_);
    }

private:
    const CallLog* log_ = nullptr;
    std::size_t limit_ = 0;
    bool on_ = true;
};

/// Core that is running until a test stops it.
// uses-cert: stamp GOLD 460E-CD99-269D-BC1C
class FakeCoreProbe : public ICoreProbe {
public:
    /// Models a stopped core.
    // uses-cert: stamp GOLD 076C-ECC6-CB86-9DDD
    void stop() noexcept { running_ = false; }

    /// Models a core that runs again.
    // uses-cert: stamp GOLD 9D7B-BD41-5782-32B4
    void start() noexcept { running_ = true; }

    /// The running word, or CoreNotRunning while stopped.
    [[nodiscard]] std::expected<CoreStatusWord, DspError>
    // uses-cert: stamp GOLD FA17-C892-30A7-078F
    check() const override
    {
        if (!running_) {
            return std::unexpected(DspError::CoreNotRunning);
        }
        return CoreStatusWord{};
    }

    /// It reads no chip: there is no word to tell.
    // uses-cert: stamp GOLD 9B29-6114-1068-94BA
    [[nodiscard]] std::optional<CoreStatusWord> lastRead() const override
    {
        return std::nullopt;
    }

private:
    bool running_ = true;
};

/// Clock that reads what the test set; it may be read from another thread.
// uses-cert: stamp GOLD C92A-BC35-5F4F-916C
class FakeDspClock : public IDspClock {
public:
    /// Moves the clock to this time since boot.
    // uses-cert: stamp GOLD 0135-8F89-FCDD-19F4
    void set(std::uint32_t milliseconds) noexcept { now_ = milliseconds; }

    /// Lets time pass.
    // uses-cert: stamp GOLD 4F36-B1CE-F1D9-DB14
    void advance(std::chrono::milliseconds by) noexcept
    {
        now_ += by.count();
    }

    /// The reading.
    // uses-cert: stamp GOLD AFE8-B93C-1556-6238
    [[nodiscard]] BootInstant now() const override
    {
        return BootInstant{std::chrono::milliseconds{now_.load()}};
    }

private:
    std::atomic<std::int64_t> now_{0};
};

/// Board options that answer what a test put there. Untouched, the option
/// is stored On.
// uses-cert: stamp GOLD 0EA7-0A05-88DA-EC8B
class FakeBoardOptions : public IBoardOptions {
public:
    /// Sets the answer: a value, no key, or the error of a failed read.
    // uses-cert: stamp GOLD 47F0-B06C-E9F5-79EF
    void answer(StoredEspI2s option) { option_ = option; }

    /// The stored answer.
    // uses-cert: stamp GOLD 393A-9A8F-F122-EB6B
    [[nodiscard]] StoredEspI2s espI2s() const override
    {
        return option_;
    }

private:
    StoredEspI2s option_{Esp32I2s::On};
};

}  // namespace dsp::fakes
