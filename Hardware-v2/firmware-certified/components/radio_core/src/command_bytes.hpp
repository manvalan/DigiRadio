// uses-cert: stamp-file GOLD 71C8-8ED3-96C5-6FAB
/// @file
/// Pieces shared by the builders of the Si4684 commands.
#pragma once

#include <cstdint>

#include "radio/si_command.hpp"

namespace radio::detail {

/// Command that starts with the opcode and ARG1.
[[nodiscard]] SiCommand startCommand(std::uint8_t opcode,
                                     std::uint8_t arg1) noexcept;

/// Adds a 16-bit number, low byte first.
void appendLe16(SiCommand& command, std::uint16_t value) noexcept;

}  // namespace radio::detail
