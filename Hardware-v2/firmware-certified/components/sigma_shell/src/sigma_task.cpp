// uses-cert: stamp-file GOLD A8D1-E23E-B473-43EB
/// @file
/// The network task of the bridge.

#include "sigma_shell/sigma_task.hpp"

#include "sigma_shell/sigma_shell_constants.hpp"

namespace sigma_shell {

namespace {

/// Every turn waits on the bridge or on a socket, so the loop never spins.
// uses-cert: stamp GOLD 1371-81DF-84E6-7D4E
void runServer(void* context)
{
    auto& server = *static_cast<dsp::SigmaServer*>(context);
    for (;;) {
        server.runOnce();
    }
}

}  // namespace

// uses-cert: stamp GOLD 0764-1A5E-2DD0-9F0C
boot_shell::EspResult<void> startSigmaTask(
    boot_shell::IEspTaskApi& tasks, dsp::SigmaServer& server)
{
    return tasks.createTask({runServer, &server, kSigmaTaskName,
        kSigmaTaskStackWords, kSigmaTaskPriority});
}

}  // namespace sigma_shell
