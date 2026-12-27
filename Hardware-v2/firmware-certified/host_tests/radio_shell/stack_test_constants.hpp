// uses-cert: stamp-file GOLD 8A7B-4CAC-8650-02E4
/// @file
/// Values of the stack tests of the radio task.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio_shell_test {

/// The byte a painted stack is filled with before its thread runs.
constexpr std::uint8_t kStackPaint = 0xA5;

/// The stack of the host thread that plays the radio task. On the board
/// the task has kRadioTaskStackBytes, 12 KB, and the full DAB scan went
/// past them (frames of the ELF: about 13.4 KB). Host frames are not those
/// of the board: the host tests build at -O0 for x86-64, glibc puts the
/// thread's own block (TCB and TLS, about 2.5 KB) at the top of a stack it
/// is given, and no host thread can have less than PTHREAD_STACK_MIN,
/// 16 KB. So the size comes from what the sweep of one full ensemble
/// measured on the host (painted stack, 27/12): 19 928 B with the
/// ServiceList copied by value, the panic of the board, and 9 496 B with
/// the list lent and filled where it is kept. 16 KB lies between the two:
/// the copies go past the guard page and die, the fixed path keeps more
/// than kStackMargin free.
constexpr std::size_t kHostRadioStack = 16384;

/// The free stack the sweep must leave, as asked of the board.
constexpr std::size_t kStackMargin = 4096;

/// Whether a sanitizer grows every frame (TSan: the sweep leaves 3.6 KB of
/// the 16): the sizes above hold for the plain host build only.
#if defined(__SANITIZE_THREAD__) || defined(__SANITIZE_ADDRESS__)
constexpr bool kSanitizedFrames = true;
#else
constexpr bool kSanitizedFrames = false;
#endif

}  // namespace radio_shell_test
