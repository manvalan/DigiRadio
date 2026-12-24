// uses-cert: stamp-file GOLD 52B6-341B-519C-8223
/// @file
/// The steps of one boot.

#include "boot_sequence.hpp"

#include <array>

#include "radio/boot_constants.hpp"
#include "radio/image_streamer.hpp"

namespace radio {

namespace {

/// Fields of the payload of GET_PART_INFO.
// uses-cert: stamp GOLD DE03-3E16-A9D9-FE47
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

// uses-cert: stamp GOLD 8A5E-9AF4-A19D-F682
BootSequence::BootSequence(const BootPorts& ports,
                           const BootDeadline& deadline) noexcept
    : ports_(ports), deadline_(deadline)
{
}

// uses-cert: stamp GOLD 34E3-58A0-4D6F-EA25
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

// uses-cert: stamp GOLD 3878-25A9-912A-C593
RadioStatus BootSequence::powerUp(const PowerUpParams& params)
{
    return command(radio::powerUp(params)).and_then([this] {
        ports_.delay.wait(kPowerUpSettle);
        return deadline_.inTime();
    });
}

// uses-cert: stamp GOLD 27AD-D8C2-DE1A-CF82
RadioResult<std::optional<PartInfo>> BootSequence::identify()
{
    const RadioResult<PartInfo> info = askPartInfo();
    if (!info && info.error() == RadioError::ChipMute) {
        return std::unexpected(info.error());
    }
    return info ? std::optional<PartInfo>(*info) : std::nullopt;
}

// uses-cert: stamp GOLD A8EB-1DA6-E04A-7700
RadioStatus BootSequence::load(const IImageSource& image,
                               std::span<std::uint8_t> scratch)
{
    return command(loadInit()).and_then([&] {
        ImageStreamer streamer(ports_.transport, deadline_, scratch);
        return streamer.load(image);
    });
}

// uses-cert: stamp GOLD E291-6BE3-403A-022E
void BootSequence::settlePatch()
{
    ports_.delay.wait(kPatchSettle);
}

// uses-cert: stamp GOLD BAD6-5BB1-82A7-A206
RadioResult<RunningApplication> BootSequence::start(Band band)
{
    return command(boot()).and_then(
        [this, band] { return checkRunning(band); });
}

// uses-cert: stamp GOLD D89C-9F4E-2AB7-84D6
RadioStatus BootSequence::command(const SiCommand& command)
{
    return ports_.transport.send(command).and_then(
        [this] { return deadline_.inTime(); });
}

// uses-cert: stamp GOLD A873-2BFD-780B-8FF3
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

// uses-cert: stamp GOLD A120-FDD7-93E8-B16F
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

// uses-cert: stamp GOLD ED30-3954-AEE0-D16C
RadioStatus BootSequence::driveRstb(core::PinLevel level)
{
    if (!ports_.rstb.setOutput(level)) {
        return std::unexpected(RadioError::Gpio);
    }
    return {};
}

}  // namespace radio
