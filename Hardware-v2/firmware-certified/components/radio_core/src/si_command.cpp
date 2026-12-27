// uses-cert: stamp-file GOLD 4C8C-3E62-8417-D2CB
/// @file
/// Bytes of the Si4684 commands.

#include "radio/si_command.hpp"

#include <utility>

#include "command_bytes.hpp"

namespace radio {

// uses-cert: stamp GOLD 6052-0EA8-404A-DA4E
std::span<const std::uint8_t> SiCommand::bytes() const noexcept
{
    return std::span<const std::uint8_t>(data_).first(size_);
}

// uses-cert: stamp GOLD 9C3E-4043-392F-B53F
void SiCommand::append(std::uint8_t value) noexcept
{
    if (size_ < data_.size()) {
        data_[size_] = value;
        ++size_;
    }
}

// uses-cert: stamp GOLD DB14-9618-14E5-2742
SiCommand powerUp(const PowerUpParams& params) noexcept
{
    SiCommand command = withoutArguments(kOpPowerUp);
    command.append(static_cast<std::uint8_t>(
        kPowerUpClockModeCrystal | params.extras.trSize.value()));
    command.append(params.bias.value());
    appendLe32(
        command,
        static_cast<std::uint32_t>(params.crystal.value().value()));
    command.append(params.trim.value());
    command.append(params.extras.arg9.value());
    appendZeros(command, kPowerUpPadBytes);
    command.append(params.extras.runBias.value());
    appendZeros(command, kPowerUpEndPadBytes);
    return command;
}

// uses-cert: stamp GOLD 1F52-8BFB-CAC9-AF3E
SiCommand loadInit() noexcept
{
    return withoutArguments(kOpLoadInit);
}

// uses-cert: stamp GOLD EABF-4B69-17B2-CD3A
SiCommand boot() noexcept
{
    return withoutArguments(kOpBoot);
}

// uses-cert: stamp GOLD FBD0-1F08-15A4-E7BB
SiCommand getPartInfo() noexcept
{
    return withoutArguments(kOpGetPartInfo);
}

// uses-cert: stamp GOLD D5A8-76A1-7B8D-C83A
SiCommand getSysState() noexcept
{
    return withoutArguments(kOpGetSysState);
}

// uses-cert: stamp GOLD D0BA-16BD-99B6-3F36
SiCommand setProperty(const Property& property) noexcept
{
    SiCommand command = withoutArguments(kOpSetProperty);
    appendLe16(command, std::to_underlying(property.id()));
    command.append(std::to_integer<std::uint8_t>(property.value().low()));
    command.append(std::to_integer<std::uint8_t>(property.value().high()));
    return command;
}

// uses-cert: stamp GOLD 0AC2-83DF-7598-F6EE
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
