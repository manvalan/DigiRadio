// uses-cert: stamp-file GOLD FD86-2D86-0D92-AC98
/// @file
/// Identity, stack and priority of the confirm task.
#pragma once

#include <cstdint>

#include "boot/boot_constants.hpp"
#include "boot/wifi_roam_constants.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot_shell/shell_constants.hpp"
#include "core/quantity.hpp"

namespace boot_shell {

/// Name of the confirm task in the logs.
constexpr char kConfirmTaskName[] = "confirm_task";

/// Stack of the confirm task, in bytes: xTaskCreate of ESP-IDF takes bytes,
/// not words as plain FreeRTOS does. TLS handshake for the site manifest,
/// Direttore E U6, agreed with B: mbedTLS with the IDF bundle does not fit in
/// 4 KB.
constexpr std::uint32_t kConfirmTaskStackBytes = 10240;

/// Scheduling priority of the confirm task: above the idle work, below the
/// Wi-Fi and HTTP tasks of the system.
constexpr std::uint32_t kConfirmTaskPriority = 5;

/// Identity under which the confirm task beats in the heartbeat monitor.
constexpr boot::TaskId kConfirmTaskId =
    boot::TaskId::Confirm;

/// Name of the Wi-Fi sampling task in the logs.
constexpr char kWifiTaskName[] = "wifi_task";

/// Stack of the Wi-Fi sampling task, in words of the target.
constexpr std::uint32_t kWifiTaskStackWords = 4096;

/// Scheduling priority of the Wi-Fi sampling task: the same as the confirm
/// task, above the idle work, below the Wi-Fi and HTTP tasks of the system.
constexpr std::uint32_t kWifiTaskPriority = 5;

/// Identity under which the Wi-Fi sampling task beats in the heartbeat
/// monitor.
constexpr boot::TaskId kWifiTaskId =
    boot::TaskId::Wifi;

/// Period at which the Wi-Fi link is sampled.
constexpr core::Delay<core::ms> kWifiSamplePeriod{1000};

/// Name of the BLE maintenance task.
constexpr char kBleTaskName[] = "ble_task";

/// Stack of the BLE task, in bytes in ESP-IDF: the start of the stack of
/// protocomm and NimBLE runs in this task.
constexpr std::uint32_t kBleTaskStackWords = 8192;

/// Priority of the BLE task, below the Wi-Fi and confirm tasks.
constexpr std::uint32_t kBleTaskPriority = 4;

/// Identity of the BLE task in the heartbeat monitor.
constexpr boot::TaskId kBleTaskId =
    boot::TaskId::Ble;

/// Wait between two looks of the BLE task.
constexpr core::Delay<core::ms> kBleSamplePeriod{1000};

/// Name of the task that restarts the board.
constexpr char kRestartTaskName[] = "restart_task";

/// Stack of the restart task, in bytes in ESP-IDF: the shutdown handlers of
/// the system run on it.
constexpr std::uint32_t kRestartTaskStackBytes = 4096;

/// Priority of the restart task, the same as the confirm task.
constexpr std::uint32_t kRestartTaskPriority = 5;

static_assert(kBleSamplePeriod < boot::kHeartbeatTimeout,
              "the BLE task must beat well inside the heartbeat timeout");

static_assert(kWifiSamplePeriod + boot::kRoamScanTimeLimit +
                      kScanDrainLimit <
                  boot::kHeartbeatTimeout,
              "a roaming scan given up must not stop the heartbeat");

static_assert(kWifiSamplePeriod < boot::kHeartbeatTimeout,
              "the Wi-Fi task must beat well inside the heartbeat timeout");

}  // namespace boot_shell
