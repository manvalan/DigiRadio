// uses-cert: stamp-file GOLD 5EA2-50D3-F40B-167D
/// @file
/// Bytes of the Si4684 commands.

#include "radio/si_command.hpp"

#include <utility>

#include "command_bytes.hpp"

namespace radio {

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

// uses-cert: stamp GOLD 6DB6-8687-7AF1-E150
SiCommand powerUp(const PowerUpParams& params) noexcept
{
    SiCommand command = withoutArguments(kOpPowerUp);
    command.append(kPowerUpClockMode);
    command.append(params.bias.value());
    appendLe32(
        command,
        static_cast<std::uint32_t>(params.crystal.value().value()));
    command.append(params.trim.value());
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

// uses-cert: stamp GOLD 098B-E795-3E97-0975
SiCommand setProperty(const Property& property) noexcept
{
    SiCommand command = withoutArguments(kOpSetProperty);
    appendLe16(command, std::to_underlying(property.id()));
    command.append(std::to_integer<std::uint8_t>(property.value().low()));
    command.append(std::to_integer<std::uint8_t>(property.value().high()));
    return command;
}

// uses-cert: stamp GOLD 78A2-6B11-D19F-E5E0
RadioResult<SiCommand> hostLoadHeader(
    core::Size<core::bytes> payloadBytes) noexcept
{
    if (payloadBytes <= core::Size<core::bytes>{0} ||
        payloadBytes > core::Size<core::bytes>{kMaxHostLoadPayload}) {
        return std::unexpected(RadioError::BadArgument);
    }
    SiCommand command;
    command.append(kOpHostLoad);
    appendZeros(command, kHostLoadHeaderBytes - 1);
    return command;
}

}  // namespace radio
