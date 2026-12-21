// uses-cert: stamp-file GOLD 05F4-FFC0-5029-0C9C
/// @file
/// Bytes of the Si4684 commands.

#include "radio/si_command.hpp"

namespace radio {

namespace {

/// Command that is the opcode and a zero ARG1.
// uses-cert: stamp GOLD 66AE-E25E-1279-42E8
SiCommand withoutArguments(std::uint8_t opcode) noexcept
{
    SiCommand command;
    command.append(opcode);
    command.append(kNoArgument);
    return command;
}

/// Adds a 16-bit number, low byte first.
// uses-cert: stamp GOLD 3486-A8C1-3E21-7602
void appendLe16(SiCommand& command, std::uint16_t value) noexcept
{
    command.append(static_cast<std::uint8_t>(value & kByteMask));
    command.append(static_cast<std::uint8_t>(value >> kBitsPerByte));
}

/// Adds a 32-bit number, low byte first.
// uses-cert: stamp GOLD 3CA8-7C65-94CC-C5F8
void appendLe32(SiCommand& command, std::uint32_t value) noexcept
{
    appendLe16(command, static_cast<std::uint16_t>(value & kHalfMask));
    appendLe16(command, static_cast<std::uint16_t>(value >> kBitsPerHalf));
}

/// Adds count zero bytes.
// uses-cert: stamp GOLD 41BD-28DA-A766-1B98
void appendZeros(SiCommand& command, std::size_t count) noexcept
{
    for (std::size_t index = 0; index < count; ++index) {
        command.append(0);
    }
}

}  // namespace

// uses-cert: stamp GOLD 6EFC-4708-6006-B550
std::span<const std::uint8_t> SiCommand::bytes() const noexcept
{
    return std::span<const std::uint8_t>(data_).first(size_);
}

// uses-cert: stamp GOLD 6F51-713D-C7D1-4199
void SiCommand::append(std::uint8_t value) noexcept
{
    if (size_ < data_.size()) {
        data_[size_] = value;
        ++size_;
    }
}

// uses-cert: stamp GOLD 025E-03F9-9E3E-2AD5
SiCommand powerUp(const PowerUpParams& params) noexcept
{
    SiCommand command = withoutArguments(kOpPowerUp);
    command.append(kPowerUpClockMode);
    command.append(params.ibias);
    appendLe32(command, params.xtalHz);
    command.append(params.ctun);
    command.append(kPowerUpFixedArg);
    appendZeros(command, kPowerUpPadBytes);
    command.append(kPowerUpTailArg);
    appendZeros(command, kPowerUpEndPadBytes);
    return command;
}

// uses-cert: stamp GOLD 8F50-A192-2606-4E4E
SiCommand loadInit() noexcept
{
    return withoutArguments(kOpLoadInit);
}

// uses-cert: stamp GOLD B8D3-8483-C130-1B81
SiCommand boot() noexcept
{
    return withoutArguments(kOpBoot);
}

// uses-cert: stamp GOLD FB52-4396-034D-927A
SiCommand getPartInfo() noexcept
{
    return withoutArguments(kOpGetPartInfo);
}

// uses-cert: stamp GOLD 8DBA-0440-C4FA-D8BD
SiCommand getSysState() noexcept
{
    return withoutArguments(kOpGetSysState);
}

// uses-cert: stamp GOLD B517-84D4-7202-4F5C
SiCommand setProperty(std::uint16_t id, std::uint16_t value) noexcept
{
    SiCommand command = withoutArguments(kOpSetProperty);
    appendLe16(command, id);
    appendLe16(command, value);
    return command;
}

// uses-cert: stamp GOLD 0FE0-BB35-021B-A5B9
RadioResult<SiCommand> hostLoadHeader(std::size_t payloadBytes) noexcept
{
    if (payloadBytes == 0 || payloadBytes > kMaxHostLoadPayload) {
        return std::unexpected(RadioError::BadArgument);
    }
    SiCommand command;
    command.append(kOpHostLoad);
    appendZeros(command, kHostLoadHeaderBytes - 1);
    return command;
}

}  // namespace radio
