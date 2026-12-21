// uses-cert: stamp-file GOLD CEBD-0D2E-9F4B-12BF
/// @file
/// Limits of the maintenance password accepted over BLE.
#pragma once

#include <cstddef>
#include <cstdint>

namespace ble_maint {

/// Shortest maintenance password in bytes.
constexpr std::size_t kMinPasswordBytes = 12;

/// Longest maintenance password in bytes; also the size of its buffer.
constexpr std::size_t kMaxPasswordBytes = 64;

/// First printable ASCII byte accepted in the password (space).
constexpr unsigned char kFirstPrintable = 0x20;

/// Last printable ASCII byte accepted in the password (tilde).
constexpr unsigned char kLastPrintable = 0x7E;

/// Bytes of the random salt that the SRP verifier is derived from.
constexpr std::size_t kSrpSaltBytes = 16;

/// Largest SRP verifier in bytes (the 3072-bit group of protocomm sec2).
constexpr std::size_t kSrpVerifierMaxBytes = 384;

/// Version written as the first byte of every SRP verifier record.
constexpr std::uint8_t kRecordVersion = 1;

/// Bytes of the record version field.
constexpr std::size_t kRecordVersionBytes = 1;

/// Bytes of the record field that declares the verifier length.
constexpr std::size_t kRecordLengthBytes = 2;

/// Bytes of the record CRC-32 field at the end of the record.
constexpr std::size_t kRecordChecksumBytes = 4;

/// Bytes before the salt: the version and the verifier length.
constexpr std::size_t kRecordHeaderBytes =
    kRecordVersionBytes + kRecordLengthBytes;

/// Smallest well-formed record: header, salt and checksum, no verifier byte.
constexpr std::size_t kRecordMinimumBytes =
    kRecordHeaderBytes + kSrpSaltBytes + kRecordChecksumBytes;

/// Bits in one byte; the width of every shift that spells a byte.
constexpr std::size_t kByteBits = 8;

/// Initial register of CRC-32, all bits set.
constexpr std::uint32_t kCrcInitial = 0xFFFFFFFF;

/// Mask applied to the CRC-32 register when it is read out.
constexpr std::uint32_t kCrcXorOut = 0xFFFFFFFF;

/// Reflected generator polynomial of CRC-32 (IEEE 802.3).
constexpr std::uint32_t kCrcPolynomial = 0xEDB88320;

}  // namespace ble_maint
