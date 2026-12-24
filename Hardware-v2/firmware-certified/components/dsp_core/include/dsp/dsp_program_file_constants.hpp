// uses-cert: stamp-file GOLD 31A3-EB93-6A15-D364
/// @file
/// The file of the DSP program kept on U3. Values only: no function lives
/// here.
///
/// Format, version 1, all numbers big-endian:
///   "ADPF" (4 bytes), version (u8), image length (u32),
///   CRC-32 of the image (u32), SHA-256 of the image (32 bytes), image.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"

namespace dsp {

/// First bytes of a program file.
constexpr std::array<std::uint8_t, 4> kProgramFileMagic = {
    'A', 'D', 'P', 'F'};

/// Offset of the format version in the file.
constexpr std::size_t kProgramFileVersionOffset = 4;

/// Offset of the image length in the file.
constexpr std::size_t kProgramFileLengthOffset = 5;

/// Offset of the CRC of the image in the file.
constexpr std::size_t kProgramFileCrcOffset = 9;

/// Offset of the identity of the image in the file.
constexpr std::size_t kProgramFileIdentityOffset = 13;

/// Bytes of the length field and of the CRC field.
constexpr std::size_t kProgramFileNumberBytes = 4;

/// Bytes of a program identity: a SHA-256.
constexpr std::size_t kProgramIdentityBytes = 32;

/// Bytes of the file header: 4 + 1 + 4 + 4 + 32.
constexpr std::size_t kProgramFileHeaderBytes = 45;

/// Name of the program file on U3.
constexpr std::string_view kProgramFileName = "adau-program.bin";

/// Largest program image this content expects: 128 KiB. The filesystem
/// sets no fixed limit per file, so the owner of the content declares it.
constexpr core::Size<core::bytes> kProgramImageMaxBytes{128 * 1024};

/// Largest file of this content: the largest image and the header.
constexpr core::Size<core::bytes> kProgramFileMaxBytes =
    kProgramImageMaxBytes
    + core::Size<core::bytes>{kProgramFileHeaderBytes};

/// The hexadecimal digits of a digest text, in order of value.
constexpr std::string_view kDigestDigits = "0123456789abcdef";

/// Bits held by one hexadecimal digit.
constexpr unsigned kDigestDigitBits = 4;

/// Health names of the sources, in the order of ProgramSource.
constexpr auto kProgramSourceNames = std::to_array<
    std::string_view>({"u3", "internal"});

/// Health names of the defects, in the order of ProgramFileDefect.
constexpr auto kProgramFileDefectNames = std::to_array<
    std::string_view>({"volume_not_ready", "absent", "read_error",
                       "bad_length", "bad_header", "other_program",
                       "bad_crc", "bad_image"});

}  // namespace dsp
