// uses-cert: stamp-file GOLD 7367-2A4C-1DAD-B5DE
/// @file
/// Bytes of the DAB commands.

#include "radio/dab_command.hpp"

#include "command_bytes.hpp"

namespace radio {

namespace {

/// Writes a 32-bit number, low byte first, and returns where it ends.
// uses-cert: stamp GOLD EA4F-12BF-0DE1-BC81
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
// uses-cert: stamp GOLD 1EF4-981F-A1E9-61AF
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

// uses-cert: stamp GOLD 4B3D-FB2F-C7F2-B6A5
SiCommand dabTuneFreq(DabChannel channel,
                      AntennaCapacitor capacitor) noexcept
{
    SiCommand command = withoutArguments(kOpDabTuneFreq);
    command.append(channel.index().value());
    command.append(0);
    appendLe16(command, capacitor.chipValue());
    return command;
}

// uses-cert: stamp GOLD 89D0-93B3-1F34-D8FE
SiCommand dabDigradStatus(StcAck ack) noexcept
{
    const std::uint8_t arg1 =
        ack == StcAck::Acknowledge ? kDabStcAckArg : kNoArgument;
    return withArg1(kOpDabDigradStatus, arg1);
}

// uses-cert: stamp GOLD 8D58-7305-FCF1-E9D0
SiCommand dabTakeEvents() noexcept
{
    return withArg1(kOpDabGetEventStatus, kDabEventAckArg);
}

// uses-cert: stamp GOLD E97D-11C5-D24B-C15C
SiCommand getDigitalServiceList() noexcept
{
    return withoutArguments(kOpGetDigitalServiceList);
}

// uses-cert: stamp GOLD 30ED-4B11-07CB-2270
SiCommand dabGetEnsembleInfo() noexcept
{
    return withoutArguments(kOpDabGetEnsembleInfo);
}

// uses-cert: stamp GOLD 1F93-EDCE-BEF1-7BEE
SiCommand startDigitalService(const DabServiceRef& service) noexcept
{
    return serviceCommand(kOpStartDigitalService, service);
}

// uses-cert: stamp GOLD 2629-54CB-C8DF-1DFC
SiCommand stopDigitalService(const DabServiceRef& service) noexcept
{
    return serviceCommand(kOpStopDigitalService, service);
}

// uses-cert: stamp GOLD BF57-4F0D-642D-AEAD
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
