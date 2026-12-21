// uses-cert: stamp-file GOLD 16B8-C78E-8091-14DE
/// @file
/// Bytes of the FM commands.

#include "radio/fm_command.hpp"

#include "command_bytes.hpp"

namespace radio {

// uses-cert: stamp GOLD B41D-3971-0538-CAE9
SiCommand fmTuneFreq(const FmFrequency& frequency) noexcept
{
    SiCommand command = detail::startCommand(kOpFmTuneFreq, kNoArgument);
    detail::appendLe16(command, frequency.chipUnits());
    detail::appendLe16(command, kFmAntCapAuto);
    command.append(kFmProgramId);
    return command;
}

}  // namespace radio
