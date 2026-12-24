// uses-cert: stamp-file GOLD DA66-465D-BAAA-9D7F
/// @file
/// The Bluetooth output of the board: the BT1058, always an A2DP source,
/// with its UART, its control pins and its own supervised task.
#pragma once

#include <optional>

#include "boot_shell/idf_nvs_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "boot_shell/nvs_bt_profile_memo.hpp"
#include "boot_shell/periodic_task.hpp"
#include "bt1058/bt1058_service.hpp"
#include "bt1058/bt_gpio_pins.hpp"
#include "bt1058/gate_analog_view.hpp"
#include "bt_api/bt_dsp_clock_adapter.hpp"
#include "bt_api/bt_task_body.hpp"
#include "platform_shell/idf_uart.hpp"
#include "platform_shell/idf_uart_lines.hpp"

#include "platform_side.hpp"

namespace firmware {

struct Board;

/// Where the value PROFILE had before the firmware wrote it is kept, in the
/// namespace of the Bluetooth.
// uses-cert: stamp GOLD 64F4-1874-E9BA-2C32
struct BtProfileStore {
    /// Builds the memo over the NVS seam; reads and writes nothing.
    explicit BtProfileStore(boot_shell::IEspNvsApi& nvs);

    /// Blobs of the Bluetooth namespace.
    boot_shell::NvsBlobStore blobs;
    /// The memo of PROFILE.
    boot_shell::NvsBtProfileMemo memo{blobs};
};

/// What runs on the task of the module, built at the start.
// uses-cert: stamp GOLD 89AE-5B1B-7102-E787
struct BtWork {
    /// The audio clock the service looks at.
    std::optional<bt_api::BtDspClockAdapter> dspClock;
    /// The service, then the connection by itself.
    std::optional<bt_api::BtTaskBody> body;
    /// Its supervised task.
    std::optional<boot_shell::PeriodicTask> task;
};

/// The BT1058: UART, view of the supply and control pins built with the
/// board; lines, memo, service and task from the start on.
// uses-cert: stamp GOLD 2B90-894F-18C5-6E50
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
    /// The memo the service writes PROFILE through.
    std::optional<BtProfileStore> profile;
    /// The service of the module.
    std::optional<bt1058::Bt1058Service> service;
    /// Its task and what it runs.
    BtWork work;
};

/// Installs the UART, builds the service and starts its task. A driver that
/// does not install leaves the module not started; the start goes on. A
/// command the module refuses never stops the start: the service retries
/// and publishes it.
void startBluetooth(Board& board);

}  // namespace firmware
