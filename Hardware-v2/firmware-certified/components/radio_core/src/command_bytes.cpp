// uses-cert: stamp-file GOLD DBBB-97C7-C9D9-90B0
/// @file
/// Pieces shared by the builders of the Si4684 commands.

#include "command_bytes.hpp"

namespace radio::detail {

// uses-cert: stamp GOLD 6069-A339-4CCE-4483
SiCommand startCommand(std::uint8_t opcode, std::uint8_t arg1) noexcept
{
    SiCommand command;
    command.append(opcode);
    command.append(arg1);
    return command;
}

// uses-cert: stamp GOLD 6E81-C9EB-D9AB-3230
void appendLe16(SiCommand& command, std::uint16_t value) noexcept
{
    command.append(static_cast<std::uint8_t>(value & kByteMask));
    command.append(static_cast<std::uint8_t>(value >> kBitsPerByte));
}

}  // namespace radio::detail
