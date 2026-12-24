// uses-cert: stamp-file GOLD 6056-AC99-DE6D-029E
/// @file
/// Opcodes that no command of the filesystem may ever send to U3. This
/// file holds values only.
#pragma once

#include <array>
#include <cstdint>

namespace storage {

/// Chip Erase, both opcodes.
inline constexpr std::uint8_t kOpChipErase = 0xC7;
/// Chip Erase, the second opcode.
inline constexpr std::uint8_t kOpChipEraseAlt = 0x60;
/// Write Status Register 1.
inline constexpr std::uint8_t kOpWriteStatus1 = 0x01;
/// Write Status Register 2.
inline constexpr std::uint8_t kOpWriteStatus2 = 0x31;
/// Write Status Register 3.
inline constexpr std::uint8_t kOpWriteStatus3 = 0x11;
/// Enable Reset.
inline constexpr std::uint8_t kOpEnableReset = 0x66;
/// Reset Device.
inline constexpr std::uint8_t kOpResetDevice = 0x99;

/// Opcodes that stay with the recovery of U3 or are never sent at all.
inline constexpr std::array kForbiddenU3Opcodes{
    kOpChipErase,    kOpChipEraseAlt, kOpWriteStatus1, kOpWriteStatus2,
    kOpWriteStatus3, kOpEnableReset,  kOpResetDevice};

}  // namespace storage
