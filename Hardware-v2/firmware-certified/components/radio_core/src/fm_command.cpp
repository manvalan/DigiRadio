// uses-cert: stamp-file GOLD D408-F55C-1B6E-42A2
/// @file
/// Bytes of the FM commands.

#include "radio/fm_command.hpp"

#include "command_bytes.hpp"

namespace radio {

// uses-cert: stamp GOLD 36DC-4CCF-76FC-B314
SiCommand fmTuneFreq(const FmFrequency& frequency,
                     AntennaCapacitor capacitor) noexcept
{
    SiCommand command = withArg1(kOpFmTuneFreq, kNoArgument);
    appendLe16(command, frequency.chipUnits());
    appendLe16(command, capacitor.chipValue());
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
