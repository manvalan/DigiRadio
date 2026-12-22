// uses-cert: stamp-file GOLD 2C3C-B1C7-5E57-C0DD
/// @file
/// Constants of the Bluetooth output: its UART and its task.
#pragma once

#include <cstdint>

#include "boot/heartbeat_monitor.hpp"
#include "core/quantity.hpp"
#include "platform/uart_lines.hpp"

namespace firmware {

/// Speed of the UART of the BT1058, as the module ships.
constexpr platform::BaudRate kBtUartBaud{115200};

/// Receive buffer of the UART driver of the BT1058.
constexpr platform::ByteCount kBtUartRxBuffer{4096};

/// Identity of the Bluetooth task in the heartbeat monitor.
constexpr boot::TaskId kBtTaskId = boot::TaskId::Bt;

/// Name of the Bluetooth task.
constexpr char kBtTaskName[] = "bt1058";

/// Stack of the Bluetooth task, in words of the target.
constexpr std::uint32_t kBtTaskStackWords = 4096;

/// Priority of the Bluetooth task, the one of the services.
constexpr std::uint32_t kBtTaskPriority = 4;

/// Period of the Bluetooth service.
constexpr core::Delay<core::ms> kBtPeriod{100};

static_assert(kBtPeriod < boot::kHeartbeatTimeout,
              "the Bluetooth task must beat within the heartbeat timeout");

}  // namespace firmware
