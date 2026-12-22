// uses-cert: stamp-file GOLD 6551-3E93-F368-18B5
/// @file
/// Bytes of the DAB commands.

#include "radio/dab_command.hpp"

#include "command_bytes.hpp"

namespace radio {

namespace {

/// Writes a 32-bit number, low byte first, and returns where it ends.
// uses-cert: stamp GOLD 5697-0903-D550-E42B
DabFreqListCommand::iterator writeLe32(DabFreqListCommand::iterator out,
                                       std::uint32_t value) noexcept
{
    for (std::size_t index = 0; index < kFreqBytes; ++index) {
        *out++ = static_cast<std::uint8_t>(value & kByteMask);
        value >>= kBitsPerByte;
    }
    return out;
}

/// START and STOP share the argument layout.
// uses-cert: stamp GOLD B944-4699-BA00-3502
SiCommand serviceCommand(std::uint8_t opcode,
                         const DabServiceRef& service) noexcept
{
    SiCommand command = withArg1(opcode, kDabServiceTypeAudio);
    appendZeros(command, kServicePadBytes);
    appendLe32(command, service.serviceId.value());
    appendLe32(command, service.componentId.value());
    return command;
}

}  // namespace

// uses-cert: stamp GOLD 0897-6466-24E2-586D
SiCommand dabTuneFreq(DabChannel channel,
                      AntennaCapacitor capacitor) noexcept
{
    SiCommand command = withoutArguments(kOpDabTuneFreq);
    command.append(channel.index().value());
    command.append(0);
    appendLe16(command, capacitor.chipValue());
    return command;
}

// uses-cert: stamp GOLD FDED-AF1A-1DD6-D09A
SiCommand dabDigradStatus(StcAck ack) noexcept
{
    const std::uint8_t arg1 =
        ack == StcAck::Acknowledge ? kDabStcAckArg : kNoArgument;
    return withArg1(kOpDabDigradStatus, arg1);
}

// uses-cert: stamp GOLD AAFD-6403-62DE-3588
SiCommand dabTakeEvents() noexcept
{
    return withArg1(kOpDabGetEventStatus, kDabEventAckArg);
}

// uses-cert: stamp GOLD ECFB-2191-3D08-5573
SiCommand getDigitalServiceList() noexcept
{
    return withoutArguments(kOpGetDigitalServiceList);
}

// uses-cert: stamp GOLD 5A78-4D01-86AA-0A5C
SiCommand dabGetEnsembleInfo() noexcept
{
    return withoutArguments(kOpDabGetEnsembleInfo);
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

// uses-cert: stamp GOLD A196-EA53-192A-B92E
DabFreqListCommand dabSetFreqList() noexcept
{
    DabFreqListCommand command{kOpDabSetFreqList,
                               static_cast<std::uint8_t>(kDabChannelCount)};
    auto out = command.begin() + kFreqListHeaderBytes;
    for (const std::uint32_t khz : kDabChannelKhz) {
        out = writeLe32(out, khz);
    }
    return command;
}

}  // namespace radio
