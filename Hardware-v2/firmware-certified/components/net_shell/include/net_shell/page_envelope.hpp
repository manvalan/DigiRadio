// uses-cert: stamp-file GOLD 072B-2EE1-48C9-9BE8
/// @file
/// Reading a page file: the envelope is checked before any byte is served.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "net_shell/page_image.hpp"

namespace net_shell {

/// Why a page file cannot be served.
enum class PageFileError : std::uint8_t {
    TooShort,
    TooLarge,
    BadMagic,
    BadFormat,
    LengthMismatch,
    CrcMismatch
};

/// The envelope of a page file: "DRPG", the format version, the length and
/// the CRC-32 of the gzip page that follows, all little-endian.
// uses-cert: stamp GOLD 815F-6F6A-C40D-356F
class PageEnvelope {
public:
    /// The page in the file, or why it cannot be used. The image points
    /// into file, which must outlive it.
    [[nodiscard]] static std::expected<PageImage, PageFileError> parse(
        std::span<const std::uint8_t> file);

    /// The image of a page built into the firmware, whose bytes are trusted
    /// as they are: only its tag is computed, once, here.
    [[nodiscard]] static PageImage builtIn(std::span<const std::byte> gzip);
};

}  // namespace net_shell
