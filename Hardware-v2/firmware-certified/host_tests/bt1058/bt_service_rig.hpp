// uses-cert: stamp-file GOLD 7AD4-E7FA-C461-396E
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
#include "bt_test_constants.hpp"

namespace bt1058_test {

/// Whether the fake UART takes what is written.
enum class Writes { Succeed, Fail };

/// What passed on the fake UART.
// uses-cert: stamp GOLD EFC9-C574-67D8-6D25
struct UartLog {
    /// Lines written with success.
    std::vector<std::string> written;
    /// Bytes waiting to be read.
    std::string incoming;
    /// How many reads were asked.
    std::size_t reads = 0;
    /// Whether writes work.
    Writes writes = Writes::Succeed;
};

/// UART that writes into the log and reads from it.
// uses-cert: stamp GOLD D7D8-C964-4180-1883
class FakeUart final : public platform::IUart {
public:
    /// Works on the log.
    // uses-cert: stamp GOLD 8341-E08A-2FD9-18B5
    explicit FakeUart(UartLog& log) : log_(log) {}

    /// Keeps the line, unless writes fail.
    // uses-cert: stamp GOLD 257B-E4C7-96C8-9545
    platform::PlatformResult<std::size_t> write(
        std::span<const std::uint8_t> data) override
    {
        if (log_.writes == Writes::Fail) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        log_.written.emplace_back(data.begin(), data.end());
        return data.size();
    }

    /// Gives the waiting bytes, or Timeout.
    // uses-cert: stamp GOLD 1E05-9ADD-2F48-657A
    platform::PlatformResult<std::size_t> read(
        std::span<std::uint8_t> buffer, std::uint32_t) override
    {
        ++log_.reads;
        if (log_.incoming.empty()) {
            return std::unexpected(platform::PlatformError::Timeout);
        }
        const std::size_t size =
            std::min(buffer.size(), log_.incoming.size());
        std::copy_n(log_.incoming.begin(), size, buffer.begin());
        log_.incoming.erase(0, size);
        return size;
    }

private:
    UartLog& log_;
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
// uses-cert: stamp GOLD 7AFC-9410-903C-228A
class FakeAnalog final : public bt1058::IBtAnalogView {
public:
    /// Reports the state the test set.
    // uses-cert: stamp GOLD 650C-E076-1860-4C46
    bt1058::AnalogState analog(std::uint32_t) const override
    {
        return state;
    }

    /// State it reports.
    bt1058::AnalogState state = bt1058::AnalogState::On;
};

/// Fixture: the service over the fakes.
// uses-cert: stamp GOLD 459B-8096-638A-052E
class ServiceFixture : public ::testing::Test {
protected:
    /// The fakes the service works with.
    // uses-cert: stamp GOLD CE4A-E69A-7349-B328
    struct Board {
        /// What passed on the UART.
        UartLog log;
        /// The UART.
        FakeUart uart{log};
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
    bt1058::Bt1058Service service_{
        {board_.uart, board_.pins, board_.analog, board_.cell,
         board_.pairRequest, board_.link}};
    std::uint32_t nowMs_ = kStartMs;

    // uses-cert: stamp GOLD 633B-4B26-10D9-EAEB
    boot::BtStatus status() const { return board_.cell.get(); }

    // uses-cert: stamp GOLD E0B5-CF69-FDF8-2B7E
    void step()
    {
        nowMs_ += kStepMs;
        service_.tick(core::Instant<core::ms>{
            core::Delay<core::ms>{nowMs_}});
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
