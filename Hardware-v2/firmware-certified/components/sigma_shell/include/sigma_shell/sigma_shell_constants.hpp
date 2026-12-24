// uses-cert: stamp-file GOLD 05F1-C9EC-DC00-060C
/// @file
/// Socket and task settings of the bridge shell. Values only: no function
/// lives here.
#pragma once

#include <chrono>
#include <cstdint>

namespace sigma_shell {

/// Longest block of one send: a client that reads nothing is dropped.
constexpr std::chrono::seconds kSendTimeout{5};

/// Clients the stack holds while one is served.
constexpr int kListenBacklog = 1;

/// Name of the network task of the bridge.
constexpr char kSigmaTaskName[] = "sigma_task";

/// Its stack, in bytes in ESP-IDF; the message buffers are on the heap.
constexpr std::uint32_t kSigmaTaskStackWords = 4096;

/// Its priority: below the confirm and Wi-Fi tasks.
constexpr std::uint32_t kSigmaTaskPriority = 4;

}  // namespace sigma_shell
