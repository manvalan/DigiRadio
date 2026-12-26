// uses-cert: stamp-file GOLD 7F2B-F5EB-9308-C683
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

/// Member of "network" with the state of the default event loop, and the
/// value of a loop that exists.
constexpr char kJsonEventLoopField[] = "event_loop";
constexpr char kJsonEventLoopReady[] = "ready";

}  // namespace boot
