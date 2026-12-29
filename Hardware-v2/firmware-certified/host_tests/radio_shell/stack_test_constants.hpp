// uses-cert: stamp-file GOLD 18DC-2B50-C902-0252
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
/// 16 KB. A path deeper than this dies on the guard page below it: the
/// sweep with every ServiceList copied by value used 19 928 B (painted
/// stack, 27/12), the panic of the board.
constexpr std::size_t kHostRadioStack = 16384;

/// The stack a full DAB scan of one ensemble may use on the host thread,
/// TCB and TLS included. Measured with the plain host build of the CI job
/// "certificate" (ubuntu 24.04, g++ 13, no build type: -O0): 9 496 B with
/// the list lent and filled where it is kept. One ServiceList copy put
/// back alone (mutants of Verifica 3, 27/12) uses 11 192 B (local copy in
/// readServices), 12 168 B (copy in the await of the sweep, or a local list
/// copied into the tuner) or 12 328 B (copy of the publications). 10 KB is
/// the round size nearest the middle of 9 496 and 11 192: 744 B for frames
/// that change with the code, and 952 B below the smallest copy. Another
/// compiler or level measures other frames: set it again from a
/// measurement there.
constexpr std::size_t kScanStackCeiling = 10240;

/// The stack the first turn of a full DAB scan may use on the host thread:
/// the boot of DAB and the plan that follow the StartScan (PR 374). A host
/// measure, as above: 10 648 B (Verifica 3, 29/12), about 1 KB deeper than
/// the sweep, so it has a ceiling of its own; 12 KB is the round size
/// above it. On the board K5 bounds the boot on the frames of the ELF.
constexpr std::size_t kScanBootStackCeiling = 12288;

/// The stack the desk of the DAB following may use to play a service of a
/// full ensemble whose list is loaded, measured as above: 6 600 B with the
/// list lent, 9 416 B with it copied in FollowDesk::play (mutant M2 of
/// Verifica 3). 8 KB is the round size nearest the middle of the two:
/// 1 592 B above the play of today, 1 224 B below the copy.
constexpr std::size_t kPlayStackCeiling = 8192;

/// The stack the tuner adapter may use to play a DAB service when no list
/// is published, so that it asks the radio task to load one first: the
/// path of the DAB resume on the services task (8 KB on the board).
/// Measured as above (27/12): 6 680 B when the adapter asks the box
/// whether it has services, 9 320 B when it copies the whole published
/// list to ask it (TunerControlAdapter::ensureList of v0.14.1). 8 KB is
/// the round size nearest the middle of the two: 1 512 B above the play,
/// 1 128 B below the copy.
constexpr std::size_t kAdapterPlayStackCeiling = 8192;

/// Whether a sanitizer grows every frame (TSan: the sweep leaves 3.6 KB of
/// the 16): the sizes above hold for the plain host build only.
#if defined(__SANITIZE_THREAD__) || defined(__SANITIZE_ADDRESS__)
constexpr bool kSanitizedFrames = true;
#else
constexpr bool kSanitizedFrames = false;
#endif

}  // namespace radio_shell_test
