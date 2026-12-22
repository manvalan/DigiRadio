// uses-cert: stamp-file GOLD 0E9D-7779-98F0-56F2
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
/// First word of DM1 and the size of the largest block of program v5.
constexpr std::uint16_t kSigmaDm1Address = 0x6000;
constexpr std::size_t kSigmaV5LargestBytes = 60448;
constexpr std::size_t kSigmaTwelveWords = 48;
constexpr std::uint16_t kSigmaGroupWords = 5;
constexpr std::uint16_t kSigmaTwoGroupsWords = 10;
constexpr std::size_t kSigmaTwoWordBytes = 8;
/// Ordinal of the transfer that carries the second block.
constexpr std::size_t kSecondTransfer = 2;

}  // namespace dsp::test
