// uses-cert: stamp-file GOLD DE25-41E4-D9FC-7EA1
/// @file
/// Constants of the audio mailbox and task tick host tests.
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>

namespace dsp::test {

/// Commands the mailbox holds, repeated on purpose.
constexpr std::size_t kMailboxSlots = 8;

/// Wait of a test that expects no result, and of one that expects it.
constexpr std::chrono::milliseconds kNoWait{0};
constexpr std::chrono::milliseconds kShortWait{10};
constexpr std::chrono::milliseconds kLongWait{5000};

/// Commands of the producer thread: many times the mailbox capacity.
constexpr std::size_t kProducedCommands = 100;

/// Commands whose waiter gives up while the DSP side takes them.
constexpr std::size_t kRacedCommands = 2000;

/// A source cell word that names no source.
constexpr std::int32_t kNoSourceWord = 4;

}  // namespace dsp::test
