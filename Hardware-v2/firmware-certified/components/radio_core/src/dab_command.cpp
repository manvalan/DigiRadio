// uses-cert: stamp-file GOLD 3D6C-D400-D870-0B10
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

}  // namespace radio
