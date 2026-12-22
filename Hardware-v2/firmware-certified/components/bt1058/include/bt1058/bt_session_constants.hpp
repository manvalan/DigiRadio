// uses-cert: stamp-file GOLD B776-6CB1-0952-4BA1
/// @file
/// Values of the session and of the service of the BT1058.
#pragma once

#include <cstddef>
#include <cstdint>

namespace bt1058 {

/// Pings left without answer, one after the other, that lose the module.
constexpr std::uint32_t kBtPingMissesForLost = 3;

/// Time after AT+REBOOT before the module is asked again, in ms.
constexpr std::uint32_t kBtRestartSettleMs = 3000;

/// Time between two queries of the A2DP state of a ready module, in ms.
constexpr std::uint32_t kBtA2dpPollPeriodMs = 2000;

/// Bytes read from the UART in one block.
constexpr std::size_t kBtReadChunkBytes = 64;

/// Most blocks read in one tick, so that a noisy line never holds the task.
constexpr std::size_t kBtReadChunksPerTick = 8;

}  // namespace bt1058
