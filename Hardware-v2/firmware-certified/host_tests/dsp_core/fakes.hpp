// uses-cert: stamp-file GOLD 625C-5A5E-52D4-EB9C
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
// uses-cert: stamp GOLD BD28-A0E6-CFDA-093F
struct BusWrite {
    /// Register or memory address.
    std::uint16_t address;
    /// Data bytes, in wire order.
    std::vector<std::uint8_t> data;
};

/// Bus that records writes and reads them back like a memory, keyed by the
/// start address. A safeload trigger moves the data slots to their cells. It
/// can force a value, corrupt a read or fail once.
// uses-cert: stamp GOLD 4EF0-38D5-43B1-8DDE
class FakeAdauBus : public IAdauBus {
public:
    /// Binds the bus to the shared call log.
    // uses-cert: stamp GOLD 5DB7-93ED-1E30-09FE
    explicit FakeAdauBus(CallLog& log) noexcept : log_(log) {}

    /// Makes the transfer with this ordinal (from 1) fail.
    // uses-cert: stamp GOLD 278C-910A-0374-CD44
    void failOnCall(std::size_t ordinal) noexcept { failAt_ = ordinal; }

    /// Makes reads of the address differ from what the memory holds.
    // uses-cert: stamp GOLD D7E4-306D-D8D8-35FE
    void corrupt(std::uint16_t address) noexcept { corrupted_ = address; }

    /// Forces the bytes a read of the address returns, whatever is written
    /// there. Addresses neither served nor written read as zero.
    // uses-cert: stamp GOLD 825D-B256-BD29-65D4
    void serve(std::uint16_t address, std::vector<std::uint8_t> bytes)
    {
        served_[address] = std::move(bytes);
    }

    /// Puts bytes in the memory, where a later safeload may replace them.
    // uses-cert: stamp GOLD 2B1D-5235-CA14-3964
    void preload(std::uint16_t address, std::vector<std::uint8_t> bytes)
    {
        memory_[address] = std::move(bytes);
    }

    /// Records one write.
    // uses-cert: stamp GOLD 9585-C4E6-6623-B230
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
    // uses-cert: stamp GOLD B79A-6CA1-2AC8-FFAD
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
    // uses-cert: stamp GOLD B3F2-E2A9-0384-894D
    [[nodiscard]] const std::vector<BusWrite>& writes() const noexcept
    {
        return writes_;
    }

private:
    /// Value of the four bytes of a safeload register.
    // uses-cert: stamp GOLD E2A0-0B60-8624-B9C7
    std::uint32_t registerWord(std::uint16_t address)
    {
        std::uint32_t value = 0;
        for (const std::uint8_t byte : memory_[address]) {
            value = (value << kByteBits) | byte;
        }
        return value;
    }

    /// Carries out the safeload just triggered.
    // uses-cert: stamp GOLD 3691-C6CD-8A08-70ED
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

    // uses-cert: stamp GOLD 6E0D-5F5A-2DFE-CE1A
    const std::vector<std::uint8_t>& contents(std::uint16_t address)
    {
        const auto forced = served_.find(address);
        return forced != served_.end() ? forced->second : memory_[address];
    }

    // uses-cert: stamp GOLD EFB5-9E1F-68CB-1EFA
    std::expected<void, DspError> outcome()
    {
        if (++calls_ == failAt_) {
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
    std::size_t failAt_ = 0;
};

/// Bus whose core takes time to start: each read of CORE_STATUS takes the
/// next word of the script, and the last word then stays.
// uses-cert: stamp GOLD B784-8D51-139A-1A5D
class ScriptedCoreBus : public FakeAdauBus {
public:
    using FakeAdauBus::FakeAdauBus;

    /// Answers the next reads of CORE_STATUS with these words, in turn.
    // uses-cert: stamp GOLD 6B83-F0BE-595D-2995
    void serveCoreInTurn(std::span<const std::uint16_t> words)
    {
        script_.assign(words.begin(), words.end());
    }

    /// Reads, after taking the next word of the script for CORE_STATUS.
    // uses-cert: stamp GOLD 88C5-780B-A20C-CBC7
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
// uses-cert: stamp GOLD 4199-D674-9AD4-9636
class FakeDspPins : public IDspPins {
public:
    /// Binds the pins to the shared call log.
    // uses-cert: stamp GOLD 99DC-D836-8BF3-0365
    explicit FakeDspPins(CallLog& log) noexcept : log_(log) {}

    /// Makes the action with this log name fail.
    // uses-cert: stamp GOLD 080F-48E5-C66F-A1C8
    void failOn(std::string_view action) { failing_ = action; }

    /// Records the reset being held.
    // uses-cert: stamp GOLD 2B5B-E26F-272C-96DA
    std::expected<void, DspError> holdReset() override
    {
        return act("pins.holdReset");
    }

    /// Records the reset being released.
    // uses-cert: stamp GOLD 0FDC-B226-5EFE-FA53
    std::expected<void, DspError> releaseReset() override
    {
        return act("pins.releaseReset");
    }

    /// Records SELFBOOT being released.
    // uses-cert: stamp GOLD 45F9-34E2-7276-53F6
    std::expected<void, DspError> releaseSelfBoot() override
    {
        return act("pins.releaseSelfBoot");
    }

    /// Records both lines being released.
    // uses-cert: stamp GOLD 537A-0829-95A5-D724
    std::expected<void, DspError> releaseAll() override
    {
        return act("pins.releaseAll");
    }

    /// Records SELFBOOT being held low.
    // uses-cert: stamp GOLD 84ED-F64E-0C3D-8FD7
    std::expected<void, DspError> holdSelfBootLow() override
    {
        return act("pins.holdSelfBootLow");
    }

private:
    // uses-cert: stamp GOLD 3FD2-C1A5-2188-369D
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
// uses-cert: stamp GOLD 266F-DFCD-B890-0323
class FakeDelay : public IDspDelay {
public:
    /// Binds the delay to the shared call log.
    // uses-cert: stamp GOLD 3D34-4BD3-0989-6BFB
    explicit FakeDelay(CallLog& log) noexcept : log_(log) {}

    /// Records one wait; no time passes.
    // uses-cert: stamp GOLD 048E-B7BF-979B-6767
    void waitMs(std::uint32_t milliseconds) override
    {
        log_.push_back("delay.wait " + std::to_string(milliseconds));
    }

    /// Records one short wait in microseconds; no time passes.
    // uses-cert: stamp GOLD ADC8-4D99-2681-5E03
    void wait(core::Delay<core::us> time) override
    {
        log_.push_back("delay.wait_us " + std::to_string(time.value()));
    }

private:
    CallLog& log_;
};

/// Analog supply that is on until a test switches it off.
// uses-cert: stamp GOLD 3AC6-70FB-17DF-557D
class FakeAnalogPower : public IAnalogPower {
public:
    /// Models the supply going away once this many calls were made.
    // uses-cert: stamp GOLD DB8D-C203-07CB-BDEA
    void dropWhenLogReaches(const CallLog& log, std::size_t size) noexcept
    {
        log_ = &log;
        limit_ = size;
    }

    /// Models a board whose analog supply is off.
    // uses-cert: stamp GOLD C659-56D1-03EF-8108
    void switchOff() noexcept { on_ = false; }

    /// Models the supply coming on.
    // uses-cert: stamp GOLD 22AF-459D-BD8A-07BB
    void switchOn() noexcept
    {
        on_ = true;
        log_ = nullptr;
    }

    /// State of the supply.
    // uses-cert: stamp GOLD D618-6CBE-6FA1-05B3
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
// uses-cert: stamp GOLD C857-32AB-D95C-FE49
class FakeCoreProbe : public ICoreProbe {
public:
    /// Models a stopped core.
    // uses-cert: stamp GOLD 2957-18DC-19DA-43A3
    void stop() noexcept { running_ = false; }

    /// Models a core that runs again.
    // uses-cert: stamp GOLD 594F-2ECE-D77B-E17B
    void start() noexcept { running_ = true; }

    /// The running word, or CoreNotRunning while stopped.
    [[nodiscard]] std::expected<CoreStatusWord, DspError>
    // uses-cert: stamp GOLD EF2E-00D2-5B00-743C
    check() const override
    {
        if (!running_) {
            return std::unexpected(DspError::CoreNotRunning);
        }
        return CoreStatusWord{};
    }

    /// It reads no chip: there is no word to tell.
    // uses-cert: stamp GOLD B353-F525-02A0-8D1C
    [[nodiscard]] std::optional<CoreStatusWord> lastRead() const override
    {
        return std::nullopt;
    }

private:
    bool running_ = true;
};

/// Clock that reads what the test set; it may be read from another thread.
// uses-cert: stamp GOLD D740-3749-F8EB-294D
class FakeDspClock : public IDspClock {
public:
    /// Moves the clock to this time since boot.
    // uses-cert: stamp GOLD 184F-570E-B0B2-67D4
    void set(std::uint32_t milliseconds) noexcept { now_ = milliseconds; }

    /// Lets time pass.
    // uses-cert: stamp GOLD DF92-B40B-0FDA-0F10
    void advance(std::chrono::milliseconds by) noexcept
    {
        now_ += by.count();
    }

    /// The reading.
    // uses-cert: stamp GOLD 3B39-8BF2-B212-8C8F
    [[nodiscard]] BootInstant now() const override
    {
        return BootInstant{std::chrono::milliseconds{now_.load()}};
    }

private:
    std::atomic<std::int64_t> now_{0};
};

/// Board options that answer what a test put there. Untouched, the option
/// is stored On.
// uses-cert: stamp GOLD 7321-2F43-EEB7-0123
class FakeBoardOptions : public IBoardOptions {
public:
    /// Sets the answer: a value, no key, or the error of a failed read.
    // uses-cert: stamp GOLD 57F4-8C1C-20B0-2021
    void answer(StoredEspI2s option) { option_ = option; }

    /// The stored answer.
    // uses-cert: stamp GOLD 8A6A-614D-2628-0A5B
    [[nodiscard]] StoredEspI2s espI2s() const override
    {
        return option_;
    }

private:
    StoredEspI2s option_{Esp32I2s::On};
};

}  // namespace dsp::fakes
