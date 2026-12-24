// uses-cert: stamp-file GOLD 545F-3365-7938-05B3
/// @file
/// Helpers that fill a command.

#include "command_bytes.hpp"

namespace radio {

// uses-cert: stamp GOLD 2170-6F99-9490-1552
SiCommand withArg1(std::uint8_t opcode, std::uint8_t arg1) noexcept
{
    SiCommand command;
    command.append(opcode);
    command.append(arg1);
    return command;
}

// uses-cert: stamp GOLD 7AE5-29B9-209A-B32D
SiCommand withoutArguments(std::uint8_t opcode) noexcept
{
    return withArg1(opcode, kNoArgument);
}

// uses-cert: stamp GOLD 0613-EF29-E9D9-0C93
void appendLe16(SiCommand& command, std::uint16_t value) noexcept
{
    command.append(static_cast<std::uint8_t>(value & kByteMask));
    command.append(static_cast<std::uint8_t>(value >> kBitsPerByte));
}

// uses-cert: stamp GOLD 5EDF-A2CF-17FB-5FCD
void appendLe32(SiCommand& command, std::uint32_t value) noexcept
{
    appendLe16(command, static_cast<std::uint16_t>(value & kHalfMask));
    appendLe16(command, static_cast<std::uint16_t>(value >> kBitsPerHalf));
}

// uses-cert: stamp GOLD 4BDC-146A-E446-8D37
void appendZeros(SiCommand& command, std::size_t count) noexcept
{
    for (std::size_t index = 0; index < count; ++index) {
        command.append(0);
    }
}

}  // namespace radio
