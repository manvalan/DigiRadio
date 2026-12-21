// uses-cert: stamp-file GOLD DCF4-FAEE-1FF6-6A1D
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

// uses-cert: stamp GOLD 60FD-165D-DEE2-7F7C
SiCommand fmRsqStatus(StcAck ack) noexcept
{
    const std::uint8_t arg1 =
        ack == StcAck::Clear ? kFmRsqStcAckBit : kNoArgument;
    return detail::startCommand(kOpFmRsqStatus, arg1);
}

}  // namespace radio
