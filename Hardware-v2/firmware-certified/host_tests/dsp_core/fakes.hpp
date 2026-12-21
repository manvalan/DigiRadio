// uses-cert: stamp-file GOLD 4178-6FB0-5E10-8A1B
/// @file
/// In-memory fakes of the ADAU1452 ports. Pins, delay and bus write into one
/// shared log, so a test can check the order across all of them.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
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
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_pins.hpp"
#include "dsp/run_state.hpp"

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
/// start address. It can force a value, corrupt a read or fail once.
// uses-cert: stamp GOLD 28C8-C980-93AE-F72D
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

    /// Records one write.
    // uses-cert: stamp GOLD 896B-AD3D-BF9B-67BE
    std::expected<void, DspError> write(
        std::uint16_t address, std::span<const std::uint8_t> data) override
    {
        log_.emplace_back("bus.write");
        writes_.push_back({address, {data.begin(), data.end()}});
        memory_[address] = writes_.back().data;
        return outcome();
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

/// Reset and SELFBOOT pins that record the call order.
// uses-cert: stamp GOLD 29A3-2384-0B01-0B3F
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
// uses-cert: stamp GOLD 47E8-DF03-343B-4B5F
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

private:
    CallLog& log_;
};

/// Analog supply that is on until a test switches it off.
// uses-cert: stamp GOLD 54A5-C2C7-0E7D-5568
class FakeAnalogPower : public IAnalogPower {
public:
    /// Models a board whose analog supply is off.
    // uses-cert: stamp GOLD C659-56D1-03EF-8108
    void switchOff() noexcept { on_ = false; }

    /// Models the supply coming on.
    // uses-cert: stamp GOLD 4170-741B-EC23-74E3
    void switchOn() noexcept { on_ = true; }

    /// State of the supply.
    // uses-cert: stamp GOLD 50A5-AF94-DB56-783B
    [[nodiscard]] bool analogOn() const override { return on_; }

private:
    bool on_ = true;
};

/// Core that is running until a test stops it.
// uses-cert: stamp GOLD 09BE-DD4A-2B48-7CD6
class FakeRunState : public IDspRunState {
public:
    /// Models a stopped core.
    // uses-cert: stamp GOLD AA07-9E41-207A-37A2
    void stop() noexcept { running_ = false; }

    /// Run state of the core.
    // uses-cert: stamp GOLD 9F2F-CD59-AF34-CB30
    [[nodiscard]] bool running() const override { return running_; }

private:
    bool running_ = true;
};

/// Board options that answer what a test put there. Untouched, the option
/// is On.
// uses-cert: stamp GOLD 44DA-0A39-D476-57E4
class FakeBoardOptions : public IBoardOptions {
public:
    /// Sets the answer: a value, or the error of an unreadable option.
    // uses-cert: stamp GOLD 8550-37C9-CA4D-FCF7
    void answer(std::expected<Esp32I2s, DspError> option) { option_ = option; }

    /// The stored answer.
    // uses-cert: stamp GOLD 9979-C744-D41A-8D86
    [[nodiscard]] std::expected<Esp32I2s, DspError> espI2s() const override
    {
        return option_;
    }

private:
    std::expected<Esp32I2s, DspError> option_{Esp32I2s::On};
};

}  // namespace dsp::fakes
