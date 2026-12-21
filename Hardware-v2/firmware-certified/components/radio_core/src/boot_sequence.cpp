// uses-cert: stamp-file GOLD 84FA-F0E3-AC7A-6F1F
/// @file
/// The steps of one boot.

#include "boot_sequence.hpp"

#include <array>

#include "radio/boot_constants.hpp"
#include "radio/image_streamer.hpp"

namespace radio {

namespace {

/// Fields of the payload of GET_PART_INFO.
// uses-cert: stamp GOLD D8E4-4F6F-5D19-86CE
RadioResult<PartInfo> partInfoOf(
    std::span<const std::uint8_t> payload) noexcept
{
    if (payload.size() <= kPartInfoPartAt + 1) {
        return std::unexpected(RadioError::BadReply);
    }
    const unsigned high = payload[kPartInfoPartAt + 1];
    return PartInfo{
        .chipRevision = payload[kPartInfoRevisionAt],
        .romId = payload[kPartInfoRomIdAt],
        .part = static_cast<std::uint16_t>(payload[kPartInfoPartAt] |
                                           (high << kBitsPerByte))};
}

}  // namespace

// uses-cert: stamp GOLD EA92-43FE-2D06-2B78
BootSequence::BootSequence(const BootPorts& ports,
                           const BootDeadline& deadline) noexcept
    : ports_(ports), deadline_(deadline)
{
}

// uses-cert: stamp GOLD 6BA2-087B-36DF-77B9
RadioStatus BootSequence::reset()
{
    return driveRstb(kRstbAsserted).and_then([this] {
        ports_.delay.waitMs(kResetLowMs);
        return driveRstb(kRstbReleased).and_then([this] {
            ports_.delay.waitMs(kResetSettleMs);
            return deadline_.inTime();
        });
    });
}

// uses-cert: stamp GOLD 166A-8340-CBE2-97BB
RadioStatus BootSequence::powerUp(const PowerUpParams& params)
{
    return command(radio::powerUp(params)).and_then([this] {
        ports_.delay.waitMs(kPowerUpSettleMs);
        return deadline_.inTime();
    });
}

// uses-cert: stamp GOLD 76E0-0C1A-5235-92E1
RadioResult<std::optional<PartInfo>> BootSequence::identify()
{
    const RadioResult<PartInfo> info = askPartInfo();
    if (!info && info.error() == RadioError::ChipMute) {
        return std::unexpected(info.error());
    }
    return info ? std::optional<PartInfo>(*info) : std::nullopt;
}

// uses-cert: stamp GOLD 7082-C305-7136-8D5D
RadioStatus BootSequence::load(const IImageSource& image,
                               std::span<std::uint8_t> scratch)
{
    return command(loadInit()).and_then([&] {
        ImageStreamer streamer(ports_.transport, deadline_, scratch);
        return streamer.load(image);
    });
}

// uses-cert: stamp GOLD FCF6-DD5C-EE98-F703
void BootSequence::settlePatch()
{
    ports_.delay.waitMs(kPatchSettleMs);
}

// uses-cert: stamp GOLD B823-149A-D8B1-3DAF
RadioResult<RunningApplication> BootSequence::start(Band band)
{
    return command(boot()).and_then(
        [this, band] { return checkRunning(band); });
}

// uses-cert: stamp GOLD D9F5-7C80-4680-5A98
RadioStatus BootSequence::command(const SiCommand& command)
{
    return ports_.transport.send(command).and_then(
        [this] { return deadline_.inTime(); });
}

// uses-cert: stamp GOLD 8D9A-D684-1CCC-D987
RadioResult<RunningApplication> BootSequence::checkRunning(Band band)
{
    std::array<std::uint8_t, kSysStateReplyBytes> buffer{};
    return command(getSysState()).and_then(
        [&]() -> RadioResult<RunningApplication> {
        const auto reply = ports_.transport.readReply(buffer);
        if (!reply) {
            return std::unexpected(reply.error());
        }
        if (reply->payload().empty()) {
            return std::unexpected(RadioError::BadReply);
        }
        return RunningApplication::from(
                static_cast<SysImage>(reply->payload().front()), band);
    });
}

// uses-cert: stamp GOLD DBD3-B9D9-6415-7A52
RadioResult<PartInfo> BootSequence::askPartInfo()
{
    std::array<std::uint8_t, kPartInfoReplyBytes> buffer{};
    const RadioStatus sent = command(getPartInfo());
    if (!sent) {
        return std::unexpected(sent.error());
    }
    return ports_.transport.readReply(buffer).and_then(
        [](const SiReply& reply) { return partInfoOf(reply.payload()); });
}

// uses-cert: stamp GOLD 15ED-F047-86FA-83C7
RadioStatus BootSequence::driveRstb(core::PinLevel level)
{
    if (!ports_.rstb.setOutput(level)) {
        return std::unexpected(RadioError::Gpio);
    }
    return {};
}

}  // namespace radio
