// uses-cert: stamp-file GOLD 900A-BAF8-649D-9EBC
/// @file
/// Numbers of the data block tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

constexpr std::uint8_t kCtsOk = 0x80;
constexpr std::uint8_t kOvfl = 0x02;
constexpr std::uint8_t kSrcStandard = 0x00;
constexpr std::uint8_t kSrcPadMot = 0x7C;
constexpr std::uint8_t kSrcPadLabel = 0x80;
constexpr std::uint8_t kSrcReserved = 0xC0;
constexpr std::uint8_t kStateErrored = 4;
constexpr std::uint8_t kStateBeyond = 5;
constexpr std::uint32_t kDataService = 0x00005280;
constexpr std::uint32_t kDataComponent = 0x0000000C;
constexpr std::uint32_t kOtherService = 0x00005281;
constexpr std::uint16_t kTooLong = 4000;
constexpr std::size_t kByteShift = 8;
constexpr std::size_t kHalfShift = 16;
constexpr std::size_t kNineBlocks = 9;
constexpr std::size_t kEightBlocks = 8;
/// Reads of one command: CTS, then the header.
constexpr std::size_t kReadsPerPeek = 2;
/// Reads of one take: CTS, header, the whole block.
constexpr std::size_t kReadsPerTake = 3;
constexpr std::uint8_t kPeekArg = 0x10;
constexpr std::uint8_t kTakeArg = 0x01;
constexpr std::uint8_t kDataOpcode = 0x84;
/// Turns of the writer and of the reader of the box.
constexpr std::size_t kBlockReads = 1000;
/// Blocks of the refusal test.
constexpr std::uint32_t kRefusedBlocks = 3;

/// Bytes of the payload of the sample block.
constexpr std::array<std::uint8_t, 2> kBlockPayload = {0x41, 0x42};

}  // namespace radio_test
