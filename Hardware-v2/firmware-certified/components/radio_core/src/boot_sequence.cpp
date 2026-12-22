// uses-cert: stamp-file GOLD 0AA2-2658-37F3-EE43
/// @file
/// The steps of one boot.

#include "boot_sequence.hpp"

#include <array>

#include "radio/boot_constants.hpp"
#include "radio/image_streamer.hpp"

namespace radio {

namespace {

/// Fields of the payload of GET_PART_INFO.
// uses-cert: stamp GOLD 7E6C-C2DF-2F5B-7932
RadioResult<PartInfo> partInfoOf(
    std::span<const std::uint8_t> payload) noexcept
{
    if (payload.size() <= kPartInfoPartAt + 1) {
        return std::unexpected(RadioError::BadReply);
    }
    const unsigned high = payload[kPartInfoPartAt + 1];
    return PartInfo{
        .chipRevision = ChipRevision{payload[kPartInfoRevisionAt]},
        .romId = RomId{payload[kPartInfoRomIdAt]},
        .part = PartNumber{static_cast<std::uint16_t>(
            payload[kPartInfoPartAt] | (high << kBitsPerByte))}};
}

}  // namespace

// uses-cert: stamp GOLD 23CC-C368-36A4-A523
BootSequence::BootSequence(const BootPorts& ports,
                           const BootDeadline& deadline) noexcept
    : ports_(ports), deadline_(deadline)
{
}

// uses-cert: stamp GOLD 5134-E16A-432A-15F3
RadioStatus BootSequence::reset()
{
    return driveRstb(kRstbAsserted).and_then([this] {
        ports_.delay.wait(kResetLow);
        return driveRstb(kRstbReleased).and_then([this] {
            ports_.delay.wait(kResetSettle);
            return deadline_.inTime();
        });
    });
}

// uses-cert: stamp GOLD 9C83-E257-25A2-5779
RadioStatus BootSequence::powerUp(const PowerUpParams& params)
{
    return command(radio::powerUp(params)).and_then([this] {
        ports_.delay.wait(kPowerUpSettle);
        return deadline_.inTime();
    });
}

// uses-cert: stamp GOLD FE00-B61C-DCED-D6F0
RadioResult<std::optional<PartInfo>> BootSequence::identify()
{
    const RadioResult<PartInfo> info = askPartInfo();
    if (!info && info.error() == RadioError::ChipMute) {
        return std::unexpected(info.error());
    }
    return info ? std::optional<PartInfo>(*info) : std::nullopt;
}

// uses-cert: stamp GOLD C281-32C2-D5C5-5053
RadioStatus BootSequence::load(const IImageSource& image,
                               std::span<std::uint8_t> scratch)
{
    return command(loadInit()).and_then([&] {
        ImageStreamer streamer(ports_.transport, deadline_, scratch);
        return streamer.load(image);
    });
}

// uses-cert: stamp GOLD 4A12-05C5-9E5B-A25C
void BootSequence::settlePatch()
{
    ports_.delay.wait(kPatchSettle);
}

// uses-cert: stamp GOLD 804C-CB5D-B2E1-95FE
RadioResult<RunningApplication> BootSequence::start(Band band)
{
    return command(boot()).and_then(
        [this, band] { return checkRunning(band); });
}

// uses-cert: stamp GOLD 15CE-C82D-6435-EC51
RadioStatus BootSequence::command(const SiCommand& command)
{
    return ports_.transport.send(command).and_then(
        [this] { return deadline_.inTime(); });
}

// uses-cert: stamp GOLD C814-AD53-5657-18AB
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

// uses-cert: stamp GOLD 8BF1-05E8-7700-F5DD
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

// uses-cert: stamp GOLD 3396-6CBB-3F1F-E2F0
RadioStatus BootSequence::driveRstb(std::uint8_t level)
{
    if (!ports_.rstb.setOutput(level)) {
        return std::unexpected(RadioError::Gpio);
    }
    return {};
}

}  // namespace radio
