// uses-cert: stamp-file GOLD B639-C906-9596-8774
/// @file
/// Helpers that fill a command, shared by the command builders.
#pragma once

#include <cstddef>
#include <cstdint>

#include "radio/si_command.hpp"

namespace radio {

/// Command that starts with the opcode and its ARG1.
[[nodiscard]] SiCommand withArg1(std::uint8_t opcode,
                                 std::uint8_t arg1) noexcept;

/// Command that is the opcode and a zero ARG1.
[[nodiscard]] SiCommand withoutArguments(std::uint8_t opcode) noexcept;

/// Adds a 16-bit number, low byte first.
void appendLe16(SiCommand& command, std::uint16_t value) noexcept;

/// Adds a 32-bit number, low byte first.
void appendLe32(SiCommand& command, std::uint32_t value) noexcept;

/// Adds count zero bytes.
void appendZeros(SiCommand& command, std::size_t count) noexcept;

}  // namespace radio
