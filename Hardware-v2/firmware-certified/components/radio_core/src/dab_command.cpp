// uses-cert: stamp-file GOLD BDE6-F807-8C07-A5EE
/// @file
/// Bytes of the DAB commands.

#include "radio/dab_command.hpp"

#include "command_bytes.hpp"

namespace radio {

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

}  // namespace radio
