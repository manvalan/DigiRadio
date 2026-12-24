// uses-cert: stamp-file GOLD B811-387E-C77C-E045
/// @file
/// Expected values of the SigmaStudio+ bridge tests.
#pragma once

#include <cstddef>
#include <cstdint>

#include "dsp_test_constants.hpp"

namespace dsp::test {

/// The largest message and one byte more.
constexpr std::size_t kSigmaLargest = 65536;
constexpr std::size_t kSigmaOversize = 65537;
/// Enough bytes to overflow the parser in one chunk.
constexpr std::size_t kSigmaFlood = 80000;
/// Block split: one largest block, one word more, and the words and
/// registers of a block.
constexpr std::size_t kSigmaOneBlock = 4080;
constexpr std::size_t kSigmaBlockAndWord = 4084;
constexpr std::size_t kSigmaBlockAndRegister = 4082;
constexpr std::uint16_t kSigmaBlockWords = 1020;
constexpr std::uint16_t kSigmaBlockRegisters = 2040;
/// First word of DM1 and the size of the largest block of program v5.1.
constexpr std::uint16_t kSigmaDm1Address = 0x6000;
constexpr std::size_t kSigmaV5LargestBytes = 60464;
constexpr std::size_t kSigmaTwelveWords = 48;
constexpr std::uint16_t kSigmaGroupWords = 5;
constexpr std::uint16_t kSigmaTwoGroupsWords = 10;
constexpr std::size_t kSigmaTwoWordBytes = 8;
/// Ordinal of the transfer that carries the second block.
constexpr std::size_t kSecondTransfer = 2;

/// First and last register of the DSP master port pins, and the registers
/// around them.
constexpr std::uint16_t kSigmaMasterPinFirst = 0xF510;
constexpr std::uint16_t kSigmaMasterPinLast = 0xF513;
constexpr std::uint16_t kSigmaBeforeMasterPins = 0xF50F;
constexpr std::uint16_t kSigmaAfterMasterPins = 0xF514;
/// Two registers.
constexpr std::size_t kSigmaTwoRegisters = 4;

}  // namespace dsp::test
