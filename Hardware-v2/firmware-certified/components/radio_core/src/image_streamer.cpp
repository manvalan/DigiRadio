// uses-cert: stamp-file GOLD 46AE-C9C7-9571-AA0E
/// @file
/// Host load of one firmware image.

#include "radio/image_streamer.hpp"

#include <algorithm>

#include "radio/boot_constants.hpp"
#include "radio/si_command.hpp"

namespace radio {

// uses-cert: stamp GOLD BDBF-D092-4692-FAC5
ImageStreamer::ImageStreamer(SiTransport& transport,
                             const BootDeadline& deadline,
                             std::span<std::uint8_t> scratch) noexcept
    : transport_(transport), deadline_(deadline), scratch_(scratch)
{
}

// uses-cert: stamp GOLD EE37-2277-4565-74B4
core::Size<core::bytes> ImageStreamer::pieceBytes() const noexcept
{
    return core::Size<core::bytes>(
        std::min(scratch_.size(), kHostLoadChunkBytes));
}

// uses-cert: stamp GOLD AC6B-A126-7FE0-8F0C
RadioStatus ImageStreamer::load(const IImageSource& image)
{
    RadioStatus outcome;
    const ImageOffset end{image.size()};
    for (ImageOffset at{core::Size<core::bytes>{0}}; outcome && at < end;
         at = at + pieceBytes()) {
        outcome = sendPiece(image, at).and_then(
            [this] { return deadline_.inTime(); });
    }
    return outcome;
}

// uses-cert: stamp GOLD 9D91-D48F-0D53-03E9
RadioStatus ImageStreamer::sendPiece(const IImageSource& image,
                                     ImageOffset offset)
{
    return readPiece(image, offset).and_then([&](const auto piece) {
        return hostLoadHeader(core::Size<core::bytes>(piece.size()))
            .and_then([&](const SiCommand& header) {
                return transport_.sendHostLoad(header, piece);
            });
    });
}

// uses-cert: stamp GOLD 3A6F-36B3-FFA2-9989
RadioResult<std::span<const std::uint8_t>> ImageStreamer::readPiece(
    const IImageSource& image, ImageOffset offset)
{
    const auto piece = scratch_.first(
        static_cast<std::size_t>(pieceBytes().value()));
    const auto left = static_cast<std::size_t>(
        (ImageOffset{image.size()} - offset).value());
    const auto wanted = piece.first(std::min(piece.size(), left));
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
