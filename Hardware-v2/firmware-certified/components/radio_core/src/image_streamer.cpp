// uses-cert: stamp-file GOLD E598-5A8C-270A-BFB1
/// @file
/// Host load of one firmware image.

#include "radio/image_streamer.hpp"

#include <algorithm>

#include "radio/boot_constants.hpp"
#include "radio/si_command.hpp"

namespace radio {

// uses-cert: stamp GOLD 86BF-F3B5-3CD9-29B8
ImageStreamer::ImageStreamer(SiTransport& transport,
                             const BootDeadline& deadline,
                             std::span<std::uint8_t> scratch) noexcept
    : transport_(transport), deadline_(deadline), scratch_(scratch)
{
}

// uses-cert: stamp GOLD EB05-E8AF-07AE-D1D2
std::size_t ImageStreamer::pieceBytes() const noexcept
{
    return std::min(scratch_.size(), kHostLoadChunkBytes);
}

// uses-cert: stamp GOLD EB88-4087-3687-2531
RadioStatus ImageStreamer::load(const IImageSource& image)
{
    RadioStatus outcome;
    for (std::size_t at = 0; outcome && at < image.size();
         at += pieceBytes()) {
        outcome = sendPiece(image, at).and_then(
            [this] { return deadline_.inTime(); });
    }
    return outcome;
}

// uses-cert: stamp GOLD DFC7-1593-3570-51E9
RadioStatus ImageStreamer::sendPiece(const IImageSource& image,
                                     std::size_t offset)
{
    const auto piece = scratch_.first(
        std::min(pieceBytes(), image.size() - offset));
    const auto got = image.read(offset, piece);
    if (!got) {
        return std::unexpected(got.error());
    }
    if (*got != piece.size()) {
        return std::unexpected(RadioError::Bus);
    }
    const auto header = hostLoadHeader(piece.size());
    if (!header) {
        return std::unexpected(header.error());
    }
    return transport_.sendHostLoad(*header, piece);
}

}  // namespace radio
