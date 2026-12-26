// uses-cert: stamp-file GOLD 0FD9-EE87-1CD3-C5C6
/// @file
/// Binary image of the DSP program, made by tools/dsp_image/make_dsp_image.py
/// from the SigmaStudio+ export. Values only: no function lives here.
///
/// Format, version 1, all numbers big-endian:
///   "ADSP" (4 bytes), version (u8), record count (u16),
///   then per record: kind (u8), address (u16), length (u16), data.
/// A delay record has address 0 and the 2-byte delay count of the export.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "dsp/dsp_constants.hpp"

namespace dsp {

/// First bytes of an image.
constexpr std::array<std::uint8_t, 4> kImageMagic = {'A', 'D', 'S', 'P'};

/// Format version this firmware reads.
constexpr std::uint8_t kImageVersion = 1;

/// Kind byte of a memory or register write.
constexpr std::uint8_t kImageKindWrite = 1;

/// Kind byte of a delay step.
constexpr std::uint8_t kImageKindDelay = 2;

/// Offset of the version byte in the image header.
constexpr std::size_t kImageVersionOffset = 4;

/// Offset of the record count in the image header.
constexpr std::size_t kImageCountOffset = 5;

/// Bytes of the image header: magic, version and record count.
constexpr std::size_t kImageHeaderBytes = 7;

/// Offset of the address in a record header.
constexpr std::size_t kRecordAddressOffset = 1;

/// Offset of the data length in a record header.
constexpr std::size_t kRecordLengthOffset = 3;

/// Bytes of a record header: kind, address and length.
constexpr std::size_t kRecordHeaderBytes = 5;

/// Address of every delay record.
constexpr std::uint16_t kDelayAddress = 0;

/// Data bytes of every delay record.
constexpr std::size_t kDelayBytes = 2;

/// Addresses an image may write, and the bytes held by one address there.
// uses-cert: stamp GOLD 5870-C8B7-B214-BCFB
struct ImageZone {
    /// First address of the zone.
    std::uint32_t first;
    /// First address after the zone.
    std::uint32_t end;
    /// Bytes of one word of the zone.
    std::size_t wordBytes;
};

/// DM0 and DM1 (20480 words each), program memory and the registers.
constexpr std::array<ImageZone, 4> kImageZones = {{
    {0x0000, 0x5000, 4},
    {0x6000, 0xB000, 4},
    {kProgramFirst, kProgramEnd, 4},
    {0xF000, 0x10000, 2},
}};

/// SHA-256 of components/dsp_core/data/dsp_program_v5.bin.
constexpr std::string_view kImageV5Sha256 =
    "e87fd3a4bbca619f75f010657bc0f3efd97cf6d3c5d8dc7e0c7e7b09a9938926";

/// SHA-256 of components/dsp_core/data/dsp_program_v6.bin.
constexpr std::string_view kImageV6Sha256 =
    "4bcc30182d415f49644ef29a25b2faa6c2ac1963bcc74d01f2df3e6486b05d9c";

}  // namespace dsp
