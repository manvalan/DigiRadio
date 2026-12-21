// uses-cert: stamp-file GOLD 1F4B-D604-DA27-34FE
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

/// Sends an image to the chip in pieces of at most kHostLoadChunkBytes, so
/// that only one piece is in RAM.
// uses-cert: stamp GOLD D380-42C4-E5BD-F2B2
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
    [[nodiscard]] std::size_t pieceBytes() const noexcept;

    /// Reads the piece that starts at an offset and sends it.
    [[nodiscard]] RadioStatus sendPiece(const IImageSource& image,
                                        std::size_t offset);

    SiTransport& transport_;
    const BootDeadline& deadline_;
    std::span<std::uint8_t> scratch_;
};

}  // namespace radio
