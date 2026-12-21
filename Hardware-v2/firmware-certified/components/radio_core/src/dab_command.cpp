// uses-cert: stamp-file GOLD 4212-1B50-6A95-DA9C
/// @file
/// Bytes of the DAB commands.

#include "radio/dab_command.hpp"

#include "command_bytes.hpp"

namespace radio {

namespace {

/// START and STOP share the argument layout.
// uses-cert: stamp GOLD 3972-A156-2A73-B43C
SiCommand serviceCommand(std::uint8_t opcode,
                         const DabServiceRef& service) noexcept
{
    SiCommand command = withArg1(opcode, kDabServiceTypeAudio);
    appendZeros(command, kServicePadBytes);
    appendLe32(command, service.serviceId);
    appendLe32(command, service.componentId);
    return command;
}

}  // namespace

// uses-cert: stamp GOLD 381C-F3D4-2943-DBEC
SiCommand dabTuneFreq(DabChannel channel) noexcept
{
    SiCommand command = withoutArguments(kOpDabTuneFreq);
    command.append(channel.index());
    command.append(0);
    appendLe16(command, kDabAntCapAuto);
    return command;
}

// uses-cert: stamp GOLD FDED-AF1A-1DD6-D09A
SiCommand dabDigradStatus(StcAck ack) noexcept
{
    const std::uint8_t arg1 =
        ack == StcAck::Acknowledge ? kDabStcAckArg : kNoArgument;
    return withArg1(kOpDabDigradStatus, arg1);
}

// uses-cert: stamp GOLD ECFB-2191-3D08-5573
SiCommand getDigitalServiceList() noexcept
{
    return withoutArguments(kOpGetDigitalServiceList);
}

// uses-cert: stamp GOLD CF34-EC77-4F61-4B3C
SiCommand startDigitalService(const DabServiceRef& service) noexcept
{
    return serviceCommand(kOpStartDigitalService, service);
}

// uses-cert: stamp GOLD FEBB-5E11-578C-A495
SiCommand stopDigitalService(const DabServiceRef& service) noexcept
{
    return serviceCommand(kOpStopDigitalService, service);
}

}  // namespace radio
