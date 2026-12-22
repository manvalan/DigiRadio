// uses-cert: stamp-file GOLD 91FB-AB4A-1143-DE44
/// @file
/// The network task of the bridge.
#pragma once

#include "boot_shell/esp_task_api.hpp"
#include "dsp/sigma_server.hpp"

namespace sigma_shell {

/// Starts the task that runs the server for ever. It sleeps while the bridge
/// is closed. The server must outlive the task.
[[nodiscard]] boot_shell::EspResult<void> startSigmaTask(
    boot_shell::IEspTaskApi& tasks, dsp::SigmaServer& server);

}  // namespace sigma_shell
