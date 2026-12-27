// uses-cert: stamp-file GOLD 7583-B2CE-8E58-1DB2
/// @file
/// Opcodes, status bits, sizes and values of the Si4684 command protocol
/// (Silicon Labs AN649). Nothing else in the radio code holds a number.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio {

/// Opcodes of the commands the radio code sends.
constexpr std::uint8_t kOpPowerUp = 0x01;
constexpr std::uint8_t kOpHostLoad = 0x04;
constexpr std::uint8_t kOpLoadInit = 0x06;
constexpr std::uint8_t kOpBoot = 0x07;
constexpr std::uint8_t kOpGetPartInfo = 0x08;
constexpr std::uint8_t kOpGetSysState = 0x09;
constexpr std::uint8_t kOpSetProperty = 0x13;
constexpr std::uint8_t kOpGetProperty = 0x14;
constexpr std::uint8_t kOpTestGetRssi = 0xE5;

/// GET_PROPERTY ARG1: how many properties the reply carries.
constexpr std::uint8_t kGetPropertyCount = 1;

/// Payload bytes of a GET_PROPERTY reply for one property (RESP4-5) and of a
/// TEST_GET_RSSI reply (RESP4-5, signed 8.8 dBuV), AN649 pp. 24 and 63.
constexpr std::size_t kWordReplyBytes = 2;

/// STATUS0 bit that says the chip is ready for the next command.
constexpr std::uint8_t kStatusCts = 0x80;

/// STATUS0 bit that says the last command was refused.
constexpr std::uint8_t kStatusErrCmd = 0x40;

/// STATUS0 value read when nothing drives the bus: all ones. A working
/// chip never reports it, so it must not count as ready or as booted.
constexpr std::uint8_t kStatusMute = 0xFF;

/// Bytes the chip clocks out before STATUS0 on a read over SPI.
constexpr std::size_t kReplyLeadInBytes = 1;

/// STATUS0 to STATUS3.
constexpr std::size_t kStatusBytes = 4;

/// Bytes read for a reply of kWordReplyBytes: lead-in, status, payload.
constexpr std::size_t kWordReplyRawBytes =
    kReplyLeadInBytes + kStatusBytes + kWordReplyBytes;

/// Largest command except the host load, with its argument bytes.
constexpr std::size_t kMaxCommandBytes = 16;

/// Bytes of the host load header: opcode and three zero bytes.
constexpr std::size_t kHostLoadHeaderBytes = 4;

/// Largest piece of firmware one host load command carries.
constexpr std::size_t kMaxHostLoadPayload = 2044;

/// Value of ARG1 for the commands that have no argument of their own.
constexpr std::uint8_t kNoArgument = 0;

/// Argument bytes of POWER_UP after ARG1: clock mode (crystal) and trim size.
constexpr std::uint8_t kPowerUpClockMode = 0x17;

/// POWER_UP argument that the datasheet fixes (bit 4 set).
constexpr std::uint8_t kPowerUpFixedArg = 0x10;

/// Last non-zero POWER_UP argument, the one the datasheet fixes at 0x18.
constexpr std::uint8_t kPowerUpTailArg = 0x18;

/// Zero bytes between the fixed argument and the tail argument.
constexpr std::size_t kPowerUpPadBytes = 3;

/// Zero bytes after the tail argument.
constexpr std::size_t kPowerUpEndPadBytes = 2;

/// Single-byte fields of POWER_UP: opcode, ARG1, clock mode, bias, trim,
/// the fixed argument and the tail argument.
constexpr std::size_t kPowerUpSingleBytes = 7;

/// Bytes of the whole POWER_UP, with the crystal frequency word.
constexpr std::size_t kPowerUpBytes = kPowerUpSingleBytes +
                                      sizeof(std::uint32_t) +
                                      kPowerUpPadBytes + kPowerUpEndPadBytes;

/// POWER_UP is the longest command: SiCommand::append() drops what does not
/// fit, so its buffer must hold all of it.
static_assert(kPowerUpBytes == kMaxCommandBytes);

/// Bits in a byte, for splitting a number into bytes.
constexpr unsigned kBitsPerByte = 8;

/// Mask of one byte.
constexpr std::uint32_t kByteMask = 0xFF;

/// Bits in a 16-bit half of a 32-bit number, and its mask.
constexpr unsigned kBitsPerHalf = 16;
constexpr std::uint32_t kHalfMask = 0xFFFF;

}  // namespace radio
