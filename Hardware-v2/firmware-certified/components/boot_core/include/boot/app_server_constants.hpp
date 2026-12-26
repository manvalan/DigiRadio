// uses-cert: stamp-file GOLD C4F5-D452-FEB8-8EBE
/// @file
/// Names of the application server in the health card.
#pragma once

namespace boot {

/// Member of "network" with the state of the application server, which
/// reuses "started" and "failed" of the stack.
constexpr char kJsonAppServerField[] = "app_server";

/// The application server has not been asked to start yet.
constexpr char kJsonAppServerWaiting[] = "waiting";

/// Member of "network" that says why the network checks of the self-test did
/// not run; written only with the stack down.
constexpr char kJsonChecksNotRunField[] = "checks_not_run";

/// Its value: the stack is not up.
constexpr char kJsonStackDown[] = "stack_down";

}  // namespace boot
