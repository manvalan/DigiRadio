// uses-cert: stamp-file GOLD D605-9242-A82E-F45B
/// @file
/// Host load of one firmware image.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/boot_deadline.hpp"
#include "radio/image_source.hpp"
#include "radio/si_transport.hpp"

namespace radio {

/// Sends an image to the chip in pieces of one length, the scratch length
/// (at most kHostLoadChunkBytes), so that only one piece is in RAM. As in the
/// legacy firmware the last piece is padded with zeros to that length.
// uses-cert: stamp GOLD C888-8D2F-AB5F-26EC
class ImageStreamer {
public:
    /// All must outlive the streamer; scratch holds one piece and must not
    /// be empty.
    ImageStreamer(SiTransport& transport,
                  const BootDeadline& deadline,
                  std::span<std::uint8_t> scratch) noexcept;

    /// Sends the whole image. Bus when it cannot be read, Timeout once the
    /// boot lasts too long, else the error of the transport.
    [[nodiscard]] RadioStatus load(const IImageSource& image);

private:
    /// Bytes of a full piece.
    [[nodiscard]] core::Size<core::bytes> pieceBytes() const noexcept;

    /// The piece that starts at an offset, read into scratch and padded.
    [[nodiscard]] RadioResult<std::span<const std::uint8_t>> readPiece(
        const IImageSource& image, ImageOffset offset);

    /// Reads the piece that starts at an offset and sends it.
    [[nodiscard]] RadioStatus sendPiece(const IImageSource& image,
                                        ImageOffset offset);

    SiTransport& transport_;
    const BootDeadline& deadline_;
    std::span<std::uint8_t> scratch_;
};

}  // namespace radio
