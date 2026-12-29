// uses-cert: stamp-file GOLD 2F84-4862-F805-A231
/// @file
/// Bytes of the FM commands.

#include "radio/fm_command.hpp"

#include "command_bytes.hpp"

namespace radio {

// uses-cert: stamp GOLD 56F6-8C91-8261-20C4
SiCommand fmTuneFreq(const FmFrequency& frequency,
                     AntennaCapacitor capacitor) noexcept
{
    SiCommand command = withArg1(kOpFmTuneFreq, kNoArgument);
    appendLe16(command, frequency.chipUnits());
    appendLe16(command, capacitor.chipValue());
    command.append(kFmProgramId);
    return command;
}

// uses-cert: stamp GOLD 9310-DC4F-F868-455C
SiCommand fmRsqStatus(StcAck ack) noexcept
{
    const std::uint8_t arg1 =
        ack == StcAck::Clear ? kFmRsqStcAckBit : kNoArgument;
    return withArg1(kOpFmRsqStatus, arg1);
}

// uses-cert: stamp GOLD DB30-B040-92BF-79E8
SiCommand fmSeekStart(SeekWay way, SeekWrap wrap) noexcept
{
    const std::uint8_t up = way == SeekWay::Up ? kFmSeekUpBit : kNoArgument;
    const std::uint8_t round =
        wrap == SeekWrap::Wrap ? kFmSeekWrapBit : kNoArgument;
    SiCommand command = withArg1(kOpFmSeekStart, kNoArgument);
    command.append(static_cast<std::uint8_t>(up | round));
    command.append(kNoArgument);
    appendLe16(command, AntennaCapacitor::automatic().chipValue());
    return command;
}

// uses-cert: stamp GOLD A737-C850-1D1C-2823
SiCommand fmRsqCancel() noexcept
{
    return withArg1(kOpFmRsqStatus, kFmRsqCancelBit);
}

// uses-cert: stamp GOLD 39C4-8467-141E-F650
SiCommand fmAcfStatus() noexcept
{
    return withArg1(kOpFmAcfStatus, kNoArgument);
}

}  // namespace radio
