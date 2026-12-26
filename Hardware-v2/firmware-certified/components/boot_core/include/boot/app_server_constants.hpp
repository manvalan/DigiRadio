// uses-cert: stamp-file GOLD BC2A-18BB-E86B-1E5F
/// @file
/// Names of the application server in the health card.
#pragma once

namespace boot {

/// Member of "network" with the state of the application server, which
/// reuses "started" and "failed" of the stack.
constexpr char kJsonAppServerField[] = "app_server";

/// The application server has not been asked to start yet.
constexpr char kJsonAppServerWaiting[] = "waiting";

}  // namespace boot
