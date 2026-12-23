// uses-cert: stamp-file GOLD 4382-21F9-EE23-7DD2
/// @file
/// The Bluetooth output of the board: the BT1058, always an A2DP source,
/// with its UART, its control pins and its own supervised task.
#pragma once

#include <optional>

#include "boot_shell/periodic_task.hpp"
#include "bt1058/bt1058_service.hpp"
#include "bt1058/bt_gpio_pins.hpp"
#include "bt1058/gate_analog_view.hpp"
#include "platform_shell/idf_uart.hpp"
#include "platform_shell/idf_uart_lines.hpp"

#include "platform_side.hpp"

namespace firmware {

struct Board;

/// The BT1058: UART, view of the supply and control pins built with the
/// board; lines, service and task from the start on.
// uses-cert: stamp GOLD 6C17-84B0-42B7-55E0
struct BtSide {
    /// Builds the port and the pins; touches no pin and installs nothing.
    BtSide(PlatformSide& side, const core::IMonotonicClock& uptime);

    /// UART1, to the module.
    platform_shell::IdfUart uart;
    /// The analog supply, only looked at.
    bt1058::GateAnalogView analog;
    /// RESET and SYS_CTRL, driven only while the supply is usable.
    bt1058::BtGpioPins pins;
    /// TX and RX of UART1, once its driver is installed.
    std::optional<platform_shell::IdfUartLines> lines;
    /// The service of the module.
    std::optional<bt1058::Bt1058Service> service;
    /// Its supervised task.
    std::optional<boot_shell::PeriodicTask> task;
};

/// Installs the UART, builds the service and starts its task. A driver that
/// does not install leaves the module not started; the start goes on. A
/// command the module refuses never stops the start: the service retries
/// and publishes it.
void startBluetooth(Board& board);

}  // namespace firmware
