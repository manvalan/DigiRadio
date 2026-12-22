// uses-cert: stamp-file GOLD D32B-C5FE-5D24-D153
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

// uses-cert: stamp GOLD B771-E999-9F08-F3AE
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

// uses-cert: stamp GOLD 96AB-477A-0B64-B9E0
SiCommand fmRsqCancel() noexcept
{
    return withArg1(kOpFmRsqStatus, kFmRsqCancelBit);
}

}  // namespace radio
