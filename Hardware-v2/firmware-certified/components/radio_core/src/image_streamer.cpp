// uses-cert: stamp-file GOLD 1092-4926-FB7D-0E1F
/// @file
/// Host load of one firmware image.

#include "radio/image_streamer.hpp"

#include <algorithm>

#include "radio/boot_constants.hpp"
#include "radio/si_command.hpp"

namespace radio {

// uses-cert: stamp GOLD 64E6-E166-1021-7229
ImageStreamer::ImageStreamer(SiTransport& transport,
                             const BootDeadline& deadline,
                             std::span<std::uint8_t> scratch) noexcept
    : transport_(transport), deadline_(deadline), scratch_(scratch)
{
}

// uses-cert: stamp GOLD D141-780E-0FF4-A243
std::size_t ImageStreamer::pieceBytes() const noexcept
{
    return std::min(scratch_.size(), kHostLoadChunkBytes);
}

// uses-cert: stamp GOLD 3D4F-18CC-CCB9-EC8F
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

// uses-cert: stamp GOLD 7242-7599-8CAC-837F
RadioStatus ImageStreamer::sendPiece(const IImageSource& image,
                                     std::size_t offset)
{
    return readPiece(image, offset).and_then([&](const auto piece) {
        return hostLoadHeader(piece.size())
            .and_then([&](const SiCommand& header) {
                return transport_.sendHostLoad(header, piece);
            });
    });
}

// uses-cert: stamp GOLD 24CA-1037-1653-5B34
RadioResult<std::span<const std::uint8_t>> ImageStreamer::readPiece(
    const IImageSource& image, std::size_t offset)
{
    const auto piece = scratch_.first(pieceBytes());
    const auto wanted =
        piece.first(std::min(piece.size(), image.size() - offset));
    const auto got = image.read(offset, wanted);
    if (!got) {
        return std::unexpected(got.error());
    }
    if (*got != wanted.size()) {
        return std::unexpected(RadioError::Bus);
    }
    std::ranges::fill(piece.subspan(wanted.size()), std::uint8_t{0});
    return piece;
}

}  // namespace radio
