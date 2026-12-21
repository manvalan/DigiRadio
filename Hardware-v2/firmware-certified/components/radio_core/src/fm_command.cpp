// uses-cert: stamp-file GOLD 7F80-CC27-A014-9783
/// @file
/// Bytes of the FM commands.

#include "radio/fm_command.hpp"

#include "command_bytes.hpp"

namespace radio {

// uses-cert: stamp GOLD 4982-5BDE-82CD-3B94
SiCommand fmTuneFreq(const FmFrequency& frequency) noexcept
{
    SiCommand command = withArg1(kOpFmTuneFreq, kNoArgument);
    appendLe16(command, frequency.chipUnits());
    appendLe16(command, kFmAntCapAuto);
    command.append(kFmProgramId);
    return command;
}

// uses-cert: stamp GOLD F233-9BEA-5111-6F1F
SiCommand fmRsqStatus(StcAck ack) noexcept
{
    const std::uint8_t arg1 =
        ack == StcAck::Clear ? kFmRsqStcAckBit : kNoArgument;
    return withArg1(kOpFmRsqStatus, arg1);
}

}  // namespace radio
