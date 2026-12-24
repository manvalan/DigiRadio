// uses-cert: stamp-file GOLD 6AD4-520C-18D4-F2E9
/// @file
/// The network task of the bridge.

#include "sigma_shell/sigma_task.hpp"

#include "sigma_shell/sigma_shell_constants.hpp"

namespace sigma_shell {

namespace {

/// Every turn waits on the bridge or on a socket, so the loop never spins.
// uses-cert: stamp GOLD 4D96-22B5-B434-9265
void runServer(void* context)
{
    auto& server = *static_cast<dsp::SigmaServer*>(context);
    for (;;) {
        server.runOnce();
    }
}

}  // namespace

// uses-cert: stamp GOLD 34D3-3278-BCC6-B10E
boot_shell::EspResult<void> startSigmaTask(
    boot_shell::IEspTaskApi& tasks, dsp::SigmaServer& server)
{
    return tasks.createTask({runServer, &server, kSigmaTaskName,
        kSigmaTaskStackWords, kSigmaTaskPriority});
}

}  // namespace sigma_shell
