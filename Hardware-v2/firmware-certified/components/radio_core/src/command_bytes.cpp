// uses-cert: stamp-file GOLD 00B8-206D-C50B-4109
/// @file
/// Helpers that fill a command.

#include "command_bytes.hpp"

namespace radio {

// uses-cert: stamp GOLD 1638-09A3-ED76-D500
SiCommand withArg1(std::uint8_t opcode, std::uint8_t arg1) noexcept
{
    SiCommand command;
    command.append(opcode);
    command.append(arg1);
    return command;
}

// uses-cert: stamp GOLD D538-5D6C-F43C-4356
SiCommand withoutArguments(std::uint8_t opcode) noexcept
{
    return withArg1(opcode, kNoArgument);
}

// uses-cert: stamp GOLD 2A1B-A609-F569-9B38
void appendLe16(SiCommand& command, std::uint16_t value) noexcept
{
    command.append(static_cast<std::uint8_t>(value & kByteMask));
    command.append(static_cast<std::uint8_t>(value >> kBitsPerByte));
}

// uses-cert: stamp GOLD 6AB7-270A-3BAA-16BC
void appendLe32(SiCommand& command, std::uint32_t value) noexcept
{
    appendLe16(command, static_cast<std::uint16_t>(value & kHalfMask));
    appendLe16(command, static_cast<std::uint16_t>(value >> kBitsPerHalf));
}

// uses-cert: stamp GOLD C298-AF1D-43D4-A9A8
void appendZeros(SiCommand& command, std::size_t count) noexcept
{
    for (std::size_t index = 0; index < count; ++index) {
        command.append(0);
    }
}

}  // namespace radio
