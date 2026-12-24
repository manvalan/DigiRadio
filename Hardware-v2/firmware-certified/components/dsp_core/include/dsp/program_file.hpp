// uses-cert: stamp-file GOLD CCFC-A2A7-4347-2D05
/// @file
/// The program file: a fixed header and the image, checked before use.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "core/quantity.hpp"
#include "dsp/program_crc.hpp"
#include "dsp/program_identity.hpp"
#include "dsp/program_source.hpp"

namespace dsp {

/// Version of the file format.
enum class ProgramFileVersion : std::uint8_t { V1 = 1 };

/// What the header of a program file says.
// uses-cert: stamp GOLD 5303-D3A5-0FAE-D6C9
struct ProgramFileHeader {
    /// Format of the file.
    ProgramFileVersion version;
    /// Length of the image.
    core::Size<core::bytes> imageBytes;
    /// CRC of the image.
    Crc32 crc;
    /// Which program the image is.
    ProgramIdentity identity;
};

/// The image held by the file, when the file is whole, is of this format,
/// holds the expected program and its bytes are intact. Checked in this
/// order; the span refers to the bytes of the file.
[[nodiscard]] std::expected<std::span<const std::uint8_t>, ProgramFileDefect>
parseProgramFile(std::span<const std::uint8_t> file,
                 const ProgramIdentity& expected);

/// Writes the file of the image at the start of out and gives the bytes
/// written. BadLength when the image is above the maximum or out is too
/// small; nothing is written then.
[[nodiscard]] std::expected<std::span<const std::uint8_t>, ProgramFileDefect>
makeProgramFile(std::span<const std::uint8_t> image,
                const ProgramIdentity& identity,
                std::span<std::uint8_t> out);

}  // namespace dsp
