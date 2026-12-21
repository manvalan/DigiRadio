// uses-cert: stamp-file GOLD BF88-A8DB-C361-1DF6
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
constexpr std::uint8_t kRecordVersion = 2;

/// Bytes of the random salt of the hash that checks the current password.
constexpr std::size_t kHashSaltBytes = 16;

/// Bytes of the PBKDF2-HMAC-SHA256 hash of the password (the SHA-256 size).
constexpr std::size_t kPasswordHashBytes = 32;

/// PBKDF2 iterations of the hash that checks the current password. The
/// highest value that keeps the derivation under about a second on the S31;
/// Verifica measures it in the emulator and on the board.
constexpr std::uint32_t kPbkdf2Iterations = 10000;

/// User name of the SRP exchange of the maintenance link. It is not a secret:
/// the phone application is told the same name.
constexpr char kSrpUsername[] = "digiradio-maint";

/// Bytes of the record version field.
constexpr std::size_t kRecordVersionBytes = 1;

/// Bytes of the record field that declares the verifier length.
constexpr std::size_t kRecordLengthBytes = 2;

/// Bytes of the record CRC-32 field at the end of the record.
constexpr std::size_t kRecordChecksumBytes = 4;

/// Bytes before the salt: the version and the verifier length.
constexpr std::size_t kRecordHeaderBytes =
    kRecordVersionBytes + kRecordLengthBytes;

/// Bytes of the hash part of the record: its salt and the hash.
constexpr std::size_t kRecordHashBytes = kHashSaltBytes + kPasswordHashBytes;

/// Smallest well-formed record: header, salt, hash part and checksum, no
/// verifier byte.
constexpr std::size_t kRecordMinimumBytes = kRecordHeaderBytes + kSrpSaltBytes +
                                            kRecordHashBytes +
                                            kRecordChecksumBytes;

/// Largest well-formed record: the smallest one with the longest verifier.
constexpr std::size_t kRecordMaxBytes =
    kRecordMinimumBytes + kSrpVerifierMaxBytes;

/// Failed maintenance sessions tolerated before the channel starts to wait.
constexpr std::uint32_t kBleFailuresBeforeWait = 5;

/// Wait after the first failure past the tolerance, in milliseconds (1 min).
constexpr std::uint32_t kBleBaseWaitMs = 60000;

/// Longest wait the channel imposes after repeated failures (60 min).
constexpr std::uint32_t kBleMaxWaitMs = 3600000;

/// Window after a power-on boot in which a corrupt password record may be
/// replaced (2 min): the time to reach the board after plugging it in.
constexpr std::uint32_t kRecoveryWindowMs = 120000;

/// How often a closed BLE looks again for a password (10 s), so that setting
/// the password over Wi-Fi opens it without a restart.
constexpr std::uint32_t kBleRecheckMs = 10000;

/// Checks in a row that find the record gone or corrupt before a BLE that is
/// running is closed. One miss may be a passing fault.
constexpr std::uint32_t kBleMissesBeforeClose = 2;

/// Advertising interval when the channel is off: it does not advertise.
constexpr std::uint32_t kAdvOffIntervalMs = 0;

/// Advertising interval while Wi-Fi is up. The value is to be confirmed in
/// Verifica for the radio coexistence with Wi-Fi.
constexpr std::uint32_t kAdvSlowIntervalMs = 1000;

/// Advertising interval while Wi-Fi is down, so that a phone finds the
/// device quickly. The value is to be confirmed in Verifica for the radio
/// coexistence with Wi-Fi.
constexpr std::uint32_t kAdvFastIntervalMs = 100;

/// Microseconds in a millisecond.
constexpr std::int64_t kMicrosPerMilli = 1000;

/// Bits in one byte; the width of every shift that spells a byte.
constexpr std::size_t kByteBits = 8;

/// Initial register of CRC-32, all bits set.
constexpr std::uint32_t kCrcInitial = 0xFFFFFFFF;

/// Mask applied to the CRC-32 register when it is read out.
constexpr std::uint32_t kCrcXorOut = 0xFFFFFFFF;

/// Reflected generator polynomial of CRC-32 (IEEE 802.3).
constexpr std::uint32_t kCrcPolynomial = 0xEDB88320;

}  // namespace ble_maint
