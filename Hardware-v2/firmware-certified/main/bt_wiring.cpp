// uses-cert: stamp-file GOLD F8A0-E0D6-487C-CFEF
/// @file
/// The Bluetooth output of the board.
#include "bt_wiring.hpp"

#include <cstdint>
#include <utility>

#include "bt_constants.hpp"
#include "wiring.hpp"

namespace firmware {

/// RESET and SYS_CTRL are the objects of the analog bank, the ones the gate
/// floats.
// uses-cert: stamp GOLD 1C15-112F-BE09-94EB
BtSide::BtSide(PlatformSide& side, const core::IMonotonicClock& uptime)
    : uart(platform::UartPortId::Bluetooth),
      analog(side.gate),
      pins(side.analog.at<platform::kPinBtReset.value()>(),
           side.analog.at<platform::kPinBtSysCtrl.value()>(), analog,
           uptime)
{
}

namespace {

/// UART1 on the TX and RX pins of the module, without flow control.
// uses-cert: stamp GOLD 0530-EF5C-804D-D394
platform::PlatformResult<platform::UartLinkConfig> btLink()
{
    return platform::UartLinkConfig::make(platform::UartLinkFields{
        .port = platform::UartPort{static_cast<std::uint8_t>(
            platform::UartPortId::Bluetooth)},
        .tx = platform::GpioNumber{platform::kPinBtUartTx.value()},
        .rx = platform::GpioNumber{platform::kPinBtUartRx.value()},
        .baud = kBtUartBaud,
        .rxBuffer = kBtUartRxBuffer});
}

/// The driver of UART1, installed with its lines released; empty when the
/// link or the driver is refused.
// uses-cert: stamp GOLD 8C30-28A1-1DA4-CE0B
std::optional<platform_shell::IdfUartLines> installedLines()
{
    const auto link = btLink();
    if (!link) {
        return std::nullopt;
    }
    auto installed = platform_shell::IdfUartLines::install(*link);
    if (!installed) {
        return std::nullopt;
    }
    return std::move(*installed);
}

/// The plan of the Bluetooth task.
// uses-cert: stamp GOLD FC9D-A0DB-9D00-CFD8
boot_shell::PeriodicPlan btPlan()
{
    return boot_shell::PeriodicPlan{kBtTaskId, kBtTaskName,
                                    kBtTaskStackWords, kBtTaskPriority,
                                    kBtPeriod};
}

}  // namespace

// uses-cert: stamp GOLD F155-CFFB-35C8-8707
void startBluetooth(Board& board)
{
    BtSide& bt = board.services.audio.bt;
    auto lines = installedLines();
    if (!lines) {
        return;
    }
    bt.lines.emplace(std::move(*lines));
    Bluetooth& module = board.base.bluetooth;
    bt.service.emplace(bt1058::Bt1058ServiceParts{
        bt.uart, *bt.lines, bt.pins, bt.analog, module.status,
        module.pairRequest, module.link});
    Link& link = board.base.link;
    bt.task.emplace(link.tasks,
                    boot_shell::PeriodicParts{*bt.service, link.monitor,
                                              link.clock, link.delay,
                                              board.supervision.run},
                    btPlan());
    static_cast<void>(bt.task->start());
}

}  // namespace firmware
