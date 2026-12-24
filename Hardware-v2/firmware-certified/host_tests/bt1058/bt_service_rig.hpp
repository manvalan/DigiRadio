// uses-cert: stamp-file GOLD 00F8-4C3B-EC02-B264
/// @file
/// Fakes of the seams of the BT1058 service, and the rig that ties them.
#pragma once

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "bt1058/bt1058_service.hpp"
#include "bt_module_model.hpp"
#include "bt_instants.hpp"
#include "bt_test_constants.hpp"
#include "platform/byte_count.hpp"

namespace bt1058_test {

/// Whether the fake UART takes what is written.
enum class Writes { Succeed, Fail };

/// Where the fake UART lines are.
enum class Lines { Released, Connected };

/// Whether the fake UART lines do what is asked.
enum class LineCalls { Succeed, Fail };

/// What happened on the fake UART lines.
// uses-cert: stamp GOLD 99BD-BD75-E6EC-33C3
struct LinesLog {
    /// Where the lines are.
    Lines state = Lines::Released;
    /// Whether the calls work.
    LineCalls calls = LineCalls::Succeed;
    /// Connections asked.
    std::size_t connects = 0;
    /// Releases asked.
    std::size_t releases = 0;
    /// Reads and writes asked while the lines were released.
    std::size_t strayUses = 0;
};

/// What passed on the fake UART.
// uses-cert: stamp GOLD 4DBB-C565-77A4-E101
struct UartLog {
    /// Lines written with success.
    std::vector<std::string> written;
    /// Bytes waiting to be read.
    std::string incoming;
    /// How many reads were asked.
    std::size_t reads = 0;
    /// Whether writes work.
    Writes writes = Writes::Succeed;
    /// The lines of the port.
    LinesLog lines;
};

/// UART that writes into the log and reads from it.
// uses-cert: stamp GOLD 3D64-01C2-7CF2-4470
class FakeUart final : public platform::IUart {
public:
    /// Works on the log.
    // uses-cert: stamp GOLD 8341-E08A-2FD9-18B5
    explicit FakeUart(UartLog& log) : log_(log) {}

    /// Keeps the line, unless writes fail.
    // uses-cert: stamp GOLD C4F4-12E2-8163-6752
    platform::PlatformResult<core::Size<core::bytes>> write(
        std::span<const std::uint8_t> data) override
    {
        log_.lines.strayUses += log_.lines.state == Lines::Released ? 1 : 0;
        if (log_.writes == Writes::Fail) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        log_.written.emplace_back(data.begin(), data.end());
        return platform::byteCount(data.size());
    }

    /// Gives the waiting bytes, or Timeout.
    // uses-cert: stamp GOLD 1959-E325-DA5E-EB28
    platform::PlatformResult<core::Size<core::bytes>> read(
        std::span<std::uint8_t> buffer, platform::RxTimeout) override
    {
        ++log_.reads;
        log_.lines.strayUses += log_.lines.state == Lines::Released ? 1 : 0;
        if (log_.incoming.empty()) {
            return std::unexpected(platform::PlatformError::Timeout);
        }
        const std::size_t size =
            std::min(buffer.size(), log_.incoming.size());
        std::copy_n(log_.incoming.begin(), size, buffer.begin());
        log_.incoming.erase(0, size);
        return platform::byteCount(size);
    }

private:
    UartLog& log_;
};

/// UART lines that keep where they are and count the calls.
// uses-cert: stamp GOLD A023-4B2C-3227-FF1F
class FakeLines final : public platform::IUartLines {
public:
    /// Works on the log.
    // uses-cert: stamp GOLD D7B4-8934-253E-91A6
    explicit FakeLines(LinesLog& log) : log_(log) {}

    /// Connects, unless the calls fail.
    // uses-cert: stamp GOLD D2BB-6455-4B2A-FAF9
    platform::PlatformStatus connect() override
    {
        ++log_.connects;
        return moveTo(Lines::Connected);
    }

    /// Releases, unless the calls fail.
    // uses-cert: stamp GOLD 2BDC-73E0-310B-1587
    platform::PlatformStatus release() override
    {
        ++log_.releases;
        return moveTo(Lines::Released);
    }

private:
    // uses-cert: stamp GOLD 3424-F449-D787-C752
    platform::PlatformStatus moveTo(Lines state)
    {
        if (log_.calls == LineCalls::Fail) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        log_.state = state;
        return {};
    }

    LinesLog& log_;
};

/// The UART of the module and its lines, on one log.
// uses-cert: stamp GOLD B662-AF75-D3BD-881C
struct FakePort {
    /// Works on the log.
    // uses-cert: stamp GOLD 6D1F-8181-5B6E-68C6
    explicit FakePort(UartLog& log) : uart(log), lines(log.lines) {}

    /// The UART.
    FakeUart uart;
    /// Its lines.
    FakeLines lines;
};

/// Pins that keep the last mode of each, Float when never touched.
// uses-cert: stamp GOLD 6B2A-DD14-DB66-7BF2
class FakePins final : public bt1058::IBtPins {
public:
    /// Records the mode of the pin.
    // uses-cert: stamp GOLD 39F2-4A66-42F3-B001
    void set(bt1058::BtPin pin, bt1058::BtPinMode mode) override
    {
        (pin == bt1058::BtPin::Reset ? reset : sysCtrl) = mode;
    }

    /// Mode of RESET.
    bt1058::BtPinMode reset = bt1058::BtPinMode::Float;
    /// Mode of SYS_CTRL.
    bt1058::BtPinMode sysCtrl = bt1058::BtPinMode::Float;
};

/// Analog supply the test switches.
// uses-cert: stamp GOLD ECB3-CB15-6E6E-F2BE
class FakeAnalog final : public bt1058::IBtAnalogView {
public:
    /// Reports the state the test set.
    // uses-cert: stamp GOLD A47A-AFC5-A0E3-2FC2
    bt1058::AnalogState analog(core::Instant<core::ms>) const override
    {
        return state;
    }

    /// Reports the power-up the test set.
    // uses-cert: stamp GOLD 3DE9-E1F3-9D31-4F55
    core::PowerEpoch powerEpoch() const override { return epoch; }

    /// State it reports.
    bt1058::AnalogState state = bt1058::AnalogState::On;
    /// Power-up it reports.
    core::PowerEpoch epoch = core::PowerEpoch::first();
};

/// DSP clock the test switches.
// uses-cert: stamp GOLD ABA3-8E43-8347-7F8C
class FakeDspClock final : public bt1058::IBtDspClockView {
public:
    /// Reports the clock the test set.
    // uses-cert: stamp GOLD F6CB-EC90-AE50-97E6
    bt1058::DspClock dspClock() const override { return clock; }

    /// Clock it reports.
    bt1058::DspClock clock = bt1058::DspClock::Running;
};

/// Memo of PROFILE that keeps the first value, unless it fails.
// uses-cert: stamp GOLD AADC-C238-EDBA-8DB4
class FakeMemo final : public bt1058::IBtProfileMemo {
public:
    /// Keeps the first value.
    // uses-cert: stamp GOLD 086E-E82D-C61D-AFC0
    std::expected<void, bt1058::BtMemoError> keep(
        std::string_view value) override
    {
        if (broken) {
            return std::unexpected(bt1058::BtMemoError::Storage);
        }
        if (first.empty()) {
            first = value;
        }
        return {};
    }

    /// The value kept.
    // uses-cert: stamp GOLD 63B0-1A9F-F789-870E
    std::string kept() const override { return first; }

    /// The value kept.
    std::string first;
    /// Whether the storage fails.
    bool broken = false;
};

/// Fixture: the service over the fakes.
// uses-cert: stamp GOLD 760A-EB60-1022-3DA4
class ServiceFixture : public ::testing::Test {
protected:
    /// The fakes the service works with.
    // uses-cert: stamp GOLD 2851-971C-6C2A-F68A
    struct Board {
        /// What passed on the UART.
        UartLog log;
        /// The UART and its lines.
        FakePort port{log};
        /// The pins.
        FakePins pins;
        /// The supply.
        FakeAnalog analog;
        /// Where the status is published.
        boot::BtStatusCell cell;
        /// Where a command asks for pairing.
        bt1058::BtPairRequestCell pairRequest;
        /// Where the A2DP state and the window are published.
        bt1058::BtLinkStateCell link;
    };

    Board board_;
    bt1058::BtJobBoard jobs_;
    /// Where the state of the speaker is published.
    bt1058::BtListeningCell listening_;
    FakeMemo memo_;
    FakeDspClock dsp_;
    bt1058::Bt1058Service service_{
        {board_.port.uart, board_.port.lines, board_.pins,
         {board_.analog, dsp_}, board_.cell, {board_.pairRequest, jobs_},
         {board_.link, bt1058::SpeakerWatch{listening_},
          &memo_}}};
    std::uint32_t nowMs_ = kStartMs;

    // uses-cert: stamp GOLD 633B-4B26-10D9-EAEB
    boot::BtStatus status() const { return board_.cell.get(); }

    // uses-cert: stamp GOLD 8DA0-5C2F-8D28-D23F
    void step()
    {
        nowMs_ += kStepMs;
        service_.tick(at(nowMs_));
    }

    /// Ticks until the module is waited for.
    // uses-cert: stamp GOLD 5901-6DEC-1886-4474
    void reachWaiting()
    {
        step();
        step();
    }

    /// Runs the ticks with a module that answers every line.
    // uses-cert: stamp GOLD E81F-780E-27F8-3300
    void converse(ModuleModel& model, std::uint32_t steps)
    {
        for (std::uint32_t done = 0; done < steps; ++done) {
            const std::size_t before = board_.log.written.size();
            step();
            if (board_.log.written.size() > before) {
                answer(model, board_.log.written.back());
            }
        }
    }

    // uses-cert: stamp GOLD ADF0-1E0B-D792-96BE
    void answer(ModuleModel& model, std::string_view line)
    {
        Replies replies;
        model.take(line, replies);
        for (const std::string& reply : replies) {
            board_.log.incoming += reply + "\r\n";
        }
    }

    /// Powers up, lets the banner arrive and runs the ticks.
    // uses-cert: stamp GOLD 7C85-7C72-8795-6CF2
    void startWith(ModuleModel& model, std::uint32_t steps)
    {
        reachWaiting();
        board_.log.incoming = "+VER=1\r\n";
        converse(model, steps);
    }

    // uses-cert: stamp GOLD 61BB-41C3-44D5-5C21
    auto count(std::string_view line) const
    {
        return std::ranges::count(board_.log.written, line);
    }
};

}  // namespace bt1058_test
