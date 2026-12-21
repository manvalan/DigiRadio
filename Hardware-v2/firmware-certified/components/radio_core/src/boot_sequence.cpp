// uses-cert: stamp-file GOLD C48B-4365-7F70-8F28
/// @file
/// The steps of one boot.

#include "boot_sequence.hpp"

#include <array>

#include "radio/boot_constants.hpp"
#include "radio/image_streamer.hpp"

namespace radio {

namespace {

/// Error of an IMAGE value that is not the application of the band.
// uses-cert: stamp GOLD DBDA-D52C-8905-DAF9
RadioStatus imageStatus(std::uint8_t image, Band band) noexcept
{
    const std::uint8_t wanted =
        band == Band::Fm ? kImageFmApplication : kImageDabApplication;
    if (image == wanted) {
        return {};
    }
    return std::unexpected(image == kImageBootloader
                               ? RadioError::NotBooted
                               : RadioError::WrongBand);
}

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

// uses-cert: stamp GOLD 0679-A252-921F-5EC3
BootSequence::BootSequence(const BootPorts& ports,
                           const BootDeadline& deadline) noexcept
    : ports_(ports), deadline_(deadline)
{
}

// uses-cert: stamp GOLD 0DAC-E99F-8699-CDC5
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

// uses-cert: stamp GOLD 2493-78A7-193B-D55E
RadioStatus BootSequence::powerUp(const PowerUpParams& params)
{
    return command(radio::powerUp(params)).and_then([this] {
        ports_.delay.waitMs(kPowerUpSettleMs);
        return deadline_.inTime();
    });
}

// uses-cert: stamp GOLD 9EF0-FB48-D648-55A4
RadioResult<std::optional<PartInfo>> BootSequence::identify()
{
    const RadioResult<PartInfo> info = askPartInfo();
    if (!info && info.error() == RadioError::ChipMute) {
        return std::unexpected(info.error());
    }
    return info ? std::optional<PartInfo>(*info) : std::nullopt;
}

// uses-cert: stamp GOLD 7C5A-F249-3700-C197
RadioStatus BootSequence::load(const IImageSource& image,
                               std::span<std::uint8_t> scratch)
{
    return command(loadInit()).and_then([&] {
        ImageStreamer streamer(ports_.transport, deadline_, scratch);
        return streamer.load(image);
    });
}

// uses-cert: stamp GOLD A41E-4AAA-17C3-F0C9
void BootSequence::settlePatch()
{
    ports_.delay.waitMs(kPatchSettleMs);
}

// uses-cert: stamp GOLD 0024-13AD-7B63-A2EF
RadioStatus BootSequence::start(Band band)
{
    return command(boot()).and_then(
        [this, band] { return checkRunning(band); });
}

// uses-cert: stamp GOLD E742-07CA-E0DD-D908
RadioStatus BootSequence::command(const SiCommand& command)
{
    return ports_.transport.send(command).and_then(
        [this] { return deadline_.inTime(); });
}

// uses-cert: stamp GOLD F90D-6925-C4F6-9DDD
RadioStatus BootSequence::checkRunning(Band band)
{
    std::array<std::uint8_t, kSysStateReplyBytes> buffer{};
    return command(getSysState()).and_then([&]() -> RadioStatus {
        const auto reply = ports_.transport.readReply(buffer);
        if (!reply) {
            return std::unexpected(reply.error());
        }
        if (reply->payload().empty()) {
            return std::unexpected(RadioError::BadReply);
        }
        return imageStatus(reply->payload().front(), band);
    });
}

// uses-cert: stamp GOLD BDD2-2C89-D57A-3143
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

// uses-cert: stamp GOLD 3EA5-E376-79F8-6E0C
RadioStatus BootSequence::driveRstb(std::uint8_t level)
{
    if (!ports_.rstb.setOutput(level)) {
        return std::unexpected(RadioError::Gpio);
    }
    return {};
}

}  // namespace radio
