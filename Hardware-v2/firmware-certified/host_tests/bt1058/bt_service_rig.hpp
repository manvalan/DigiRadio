// uses-cert: stamp-file GOLD F233-1EF4-87C2-2F98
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
// uses-cert: stamp GOLD C182-4A83-D168-7342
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
// uses-cert: stamp GOLD E5C4-6941-0325-832C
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
// uses-cert: stamp GOLD CBB0-27E5-FDAA-E592
class FakeUart final : public platform::IUart {
public:
    /// Works on the log.
    // uses-cert: stamp GOLD F041-FE06-770C-7A20
    explicit FakeUart(UartLog& log) : log_(log) {}

    /// Keeps the line, unless writes fail.
    // uses-cert: stamp GOLD 358C-511C-7D37-D88B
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
    // uses-cert: stamp GOLD A6CB-75E2-7081-142D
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
// uses-cert: stamp GOLD B448-0288-60E5-9B7A
class FakeLines final : public platform::IUartLines {
public:
    /// Works on the log.
    // uses-cert: stamp GOLD 19E8-6C7B-1D76-144A
    explicit FakeLines(LinesLog& log) : log_(log) {}

    /// Connects, unless the calls fail.
    // uses-cert: stamp GOLD E040-3CEA-B8AC-5C25
    platform::PlatformStatus connect() override
    {
        ++log_.connects;
        return moveTo(Lines::Connected);
    }

    /// Releases, unless the calls fail.
    // uses-cert: stamp GOLD 97DF-35CA-4EB0-B36C
    platform::PlatformStatus release() override
    {
        ++log_.releases;
        return moveTo(Lines::Released);
    }

private:
    // uses-cert: stamp GOLD 1B08-66C5-3CBE-B561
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
// uses-cert: stamp GOLD 45B2-7BD2-C893-89C0
struct FakePort {
    /// Works on the log.
    // uses-cert: stamp GOLD C72D-4C55-9EB4-ABF5
    explicit FakePort(UartLog& log) : uart(log), lines(log.lines) {}

    /// The UART.
    FakeUart uart;
    /// Its lines.
    FakeLines lines;
};

/// Pins that keep the last mode of each, Float when never touched.
// uses-cert: stamp GOLD FD05-9702-1252-163F
class FakePins final : public bt1058::IBtPins {
public:
    /// Records the mode of the pin.
    // uses-cert: stamp GOLD A09A-DBE0-2B97-3F9E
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
// uses-cert: stamp GOLD B59B-2B7B-D032-9F4A
class FakeAnalog final : public bt1058::IBtAnalogView {
public:
    /// Reports the state the test set.
    // uses-cert: stamp GOLD 2C7E-50E3-E187-4410
    bt1058::AnalogState analog(core::Instant<core::ms>) const override
    {
        return state;
    }

    /// Reports the power-up the test set.
    // uses-cert: stamp GOLD 3727-2608-8CE6-FEDB
    core::PowerEpoch powerEpoch() const override { return epoch; }

    /// State it reports.
    bt1058::AnalogState state = bt1058::AnalogState::On;
    /// Power-up it reports.
    core::PowerEpoch epoch = core::PowerEpoch::first();
};

/// DSP clock the test switches.
// uses-cert: stamp GOLD BA06-84BB-60CF-5C6B
class FakeDspClock final : public bt1058::IBtDspClockView {
public:
    /// Reports the clock the test set.
    // uses-cert: stamp GOLD E0EE-7750-5EB3-FB3A
    bt1058::DspClock dspClock() const override { return clock; }

    /// Clock it reports.
    bt1058::DspClock clock = bt1058::DspClock::Running;
};

/// Memo of PROFILE that keeps the first value, unless it fails.
// uses-cert: stamp GOLD 25BB-A7CE-3E19-CBCF
class FakeMemo final : public bt1058::IBtProfileMemo {
public:
    /// Keeps the first value.
    // uses-cert: stamp GOLD 1F1B-A7AC-2113-DB64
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
    // uses-cert: stamp GOLD C5C6-7E58-5A21-E540
    std::string kept() const override { return first; }

    /// The value kept.
    std::string first;
    /// Whether the storage fails.
    bool broken = false;
};

/// Fixture: the service over the fakes.
// uses-cert: stamp GOLD 4C71-1542-5CA7-44B6
class ServiceFixture : public ::testing::Test {
protected:
    /// The fakes the service works with.
    // uses-cert: stamp GOLD E64F-3F22-94D8-EF5F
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

    // uses-cert: stamp GOLD 5CD1-3085-0D34-8010
    boot::BtStatus status() const { return board_.cell.get(); }

    // uses-cert: stamp GOLD D4AD-FACF-8EBE-761C
    void step()
    {
        nowMs_ += kStepMs;
        service_.tick(at(nowMs_));
    }

    /// Ticks until the module is waited for.
    // uses-cert: stamp GOLD 4594-0D0B-45E6-ECEF
    void reachWaiting()
    {
        step();
        step();
    }

    /// Runs the ticks with a module that answers every line.
    // uses-cert: stamp GOLD FA2A-AA7E-E328-C766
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

    // uses-cert: stamp GOLD 8E72-892E-34D6-E9E1
    void answer(ModuleModel& model, std::string_view line)
    {
        Replies replies;
        model.take(line, replies);
        for (const std::string& reply : replies) {
            board_.log.incoming += reply + "\r\n";
        }
    }

    /// Powers up, lets the banner arrive and runs the ticks.
    // uses-cert: stamp GOLD D276-601A-1EED-CEF9
    void startWith(ModuleModel& model, std::uint32_t steps)
    {
        reachWaiting();
        board_.log.incoming = "+VER=1\r\n";
        converse(model, steps);
    }

    // uses-cert: stamp GOLD AA4B-7397-AEF3-4BB3
    auto count(std::string_view line) const
    {
        return std::ranges::count(board_.log.written, line);
    }
};

}  // namespace bt1058_test
