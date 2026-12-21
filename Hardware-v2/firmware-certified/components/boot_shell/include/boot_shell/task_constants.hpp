// uses-cert: stamp-file GOLD E74E-CF89-2A97-4042
/// @file
/// Identity, stack and priority of the confirm task.
#pragma once

#include <cstdint>

#include "boot/boot_constants.hpp"
#include "boot/heartbeat_monitor.hpp"

namespace boot_shell {

/// Name of the confirm task in the logs.
constexpr char kConfirmTaskName[] = "confirm_task";

/// Stack of the confirm task, in words of the target.
constexpr std::uint32_t kConfirmTaskStackWords = 4096;

/// Scheduling priority of the confirm task: above the idle work, below the
/// Wi-Fi and HTTP tasks of the system.
constexpr std::uint32_t kConfirmTaskPriority = 5;

/// Identity under which the confirm task beats in the heartbeat monitor.
constexpr boot::SupervisedTask kConfirmTaskId =
    boot::SupervisedTask::Confirm;

/// Name of the Wi-Fi sampling task in the logs.
constexpr char kWifiTaskName[] = "wifi_task";

/// Stack of the Wi-Fi sampling task, in words of the target.
constexpr std::uint32_t kWifiTaskStackWords = 3072;

/// Scheduling priority of the Wi-Fi sampling task: the same as the confirm
/// task, above the idle work, below the Wi-Fi and HTTP tasks of the system.
constexpr std::uint32_t kWifiTaskPriority = 5;

/// Identity under which the Wi-Fi sampling task beats in the heartbeat
/// monitor.
constexpr boot::SupervisedTask kWifiTaskId =
    boot::SupervisedTask::Wifi;

/// Period at which the Wi-Fi link is sampled, in milliseconds.
constexpr std::uint32_t kWifiSamplePeriodMs = 1000;

/// Name of the BLE maintenance task.
constexpr char kBleTaskName[] = "ble_task";

/// Stack of the BLE task, in bytes in ESP-IDF: the start of the stack of
/// protocomm and NimBLE runs in this task.
constexpr std::uint32_t kBleTaskStackWords = 8192;

/// Priority of the BLE task, below the Wi-Fi and confirm tasks.
constexpr std::uint32_t kBleTaskPriority = 4;

/// Identity of the BLE task in the heartbeat monitor.
constexpr boot::SupervisedTask kBleTaskId =
    boot::SupervisedTask::Ble;

/// Wait between two looks of the BLE task, in milliseconds.
constexpr std::uint32_t kBleSamplePeriodMs = 1000;

static_assert(kBleSamplePeriodMs < boot::kHeartbeatTimeoutMs,
              "the BLE task must beat well inside the heartbeat timeout");

static_assert(kWifiSamplePeriodMs < boot::kHeartbeatTimeoutMs,
              "the Wi-Fi task must beat well inside the heartbeat timeout");

}  // namespace boot_shell
