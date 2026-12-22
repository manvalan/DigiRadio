// uses-cert: stamp-file GOLD A790-7D7F-FB6F-AD2F
/// @file
/// The self boot EEPROM U14 (Microchip 25AA1024, DS20001836J) on the master
/// port of the ADAU1452, its image and the writer program that reaches it.
/// Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace dsp {

/// Bytes of the EEPROM: 1 Mbit.
constexpr std::size_t kU14CapacityBytes = 0x20000;

/// Bytes of the self boot image of program v5, padding included.
constexpr std::size_t kSelfBootImageBytes = 15360;

/// SHA-256 of components/dsp_core/data/selfboot_v5.bin.
constexpr std::string_view kSelfBootV5Sha256 =
    "37d79cf6250e0807ad8bf094c4c00d9537dbd3e876bf98095ded10177a008d9f";

/// SHA-256 of components/dsp_core/data/eeprom_writer.bin.
constexpr std::string_view kWriterImageSha256 =
    "f07b2d3aaa6a37c68f61d4e2272e5d5bf4334bc4dc32ba86ea79423f9257b6c9";

/// First byte of a self boot image (ADAU1452 data sheet Rev. D, p. 52).
constexpr std::uint8_t kSelfBootSentinel = 0xAA;

/// Bytes of the header of a self boot image.
constexpr std::size_t kSelfBootHeaderBytes = 16;

/// Bytes of the header of one block: flags, base, length and jump.
constexpr std::size_t kSelfBootBlockBytes = 8;

/// Offset of the data length, in words, in a block header.
constexpr std::size_t kSelfBootLengthOffset = 4;

/// Bytes of the data length in a block header.
constexpr std::size_t kSelfBootLengthBytes = 2;

/// Bit of the first byte of a block header that marks the last block.
constexpr std::uint8_t kSelfBootLastBlock = 0x80;

/// Bytes of one word of the image.
constexpr std::size_t kSelfBootWordBytes = 4;

/// Bytes of the footer: the sum of every word before it.
constexpr std::size_t kSelfBootFooterBytes = 8;

/// Read instruction.
constexpr std::uint8_t kU14OpRead = 0x03;

/// Read-status-register instruction.
constexpr std::uint8_t kU14OpReadStatus = 0x05;

/// Read-electronic-signature instruction.
constexpr std::uint8_t kU14OpSignature = 0xAB;

/// Signature of a 25AA1024.
constexpr std::uint8_t kU14SignatureValue = 0x29;

/// Status byte of a floating line, never a real status.
constexpr std::uint8_t kU14StatusFloating = 0xFF;

/// Status bit: a write cycle is in progress.
constexpr std::uint8_t kU14StatusBusy = 0x01;

/// Status bit: writing is enabled.
constexpr std::uint8_t kU14StatusLatch = 0x02;

/// Status bits of the block protection.
constexpr std::uint8_t kU14StatusProtection = 0x0C;

/// Position of the block protection bits.
constexpr unsigned kU14StatusProtectionShift = 2;

/// Value of every byte of an erased EEPROM.
constexpr std::uint8_t kU14ErasedByte = 0xFF;

/// Bytes of an instruction with its 24-bit address.
constexpr std::size_t kU14AddressedBytes = 4;

/// Cells of the writer program that drive MP0 to MP3: slave select, data
/// out, clock and data in (its export, _PARAM.h).
constexpr std::uint16_t kWriterCellSs = 23;
constexpr std::uint16_t kWriterCellMosi = 22;
constexpr std::uint16_t kWriterCellSclk = 21;
constexpr std::uint16_t kWriterCellMiso = 20;

/// Word of a cell that drives its pin high: 1.0 in the 8.24 format.
constexpr std::int32_t kWriterCellHigh = 0x01000000;

/// Wait after a level change: a pin changes once per audio sample, 21 us at
/// 48 kHz.
constexpr std::int64_t kU14PinSettleUs = 25;

/// Bytes read by one step of the DSP task: about 23 ms of bit-banging.
constexpr std::size_t kU14ReadChunkBytes = 32;

/// The whole of a job, in percent.
constexpr std::int32_t kU14WholePercent = 100;

}  // namespace dsp
