// uses-cert: stamp-file GOLD CD51-3126-C09D-0911
/// @file
/// Limits of the maintenance password accepted over BLE.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/constants.hpp"
#include "core/quantity.hpp"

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
constexpr std::uint8_t kRecordVersion = 3;

/// Former record version, still read: it has no iterations field.
constexpr std::uint8_t kLegacyRecordVersion = 2;

/// Bytes of the random salt of the hash that checks the current password.
constexpr std::size_t kHashSaltBytes = 16;

/// Bytes of the PBKDF2-HMAC-SHA256 hash of the password (the SHA-256 size).
constexpr std::size_t kPasswordHashBytes = 32;

/// PBKDF2 iterations of the hash of a new record. The highest value that
/// keeps the derivation under about a second on the S31; Verifica measures it
/// in the emulator and on the board.
constexpr std::uint32_t kPbkdf2Iterations = 10000;

/// PBKDF2 iterations of every version 2 record. It describes records already
/// stored: it must never change.
constexpr std::uint32_t kLegacyPbkdf2Iterations = 10000;

/// Fewest PBKDF2 iterations a record may declare.
constexpr std::uint32_t kMinPbkdf2Iterations = 10000;

/// Most PBKDF2 iterations a record may declare.
constexpr std::uint32_t kMaxPbkdf2Iterations = 100000;

/// User name of the SRP exchange of the maintenance link. It is not a secret:
/// the phone application is told the same name.
constexpr char kSrpUsername[] = "digiradio-maint";

/// Bytes of the record version field.
constexpr std::size_t kRecordVersionBytes = 1;

/// Bytes of the record field that declares the verifier length.
constexpr std::size_t kRecordLengthBytes = 2;

/// Bytes of the record field that holds the PBKDF2 iterations (version 3).
constexpr std::size_t kRecordIterationsBytes = 4;

/// Bytes of the record CRC-32 field at the end of the record.
constexpr std::size_t kRecordChecksumBytes = 4;

/// Bytes before the salt: the version and the verifier length.
constexpr std::size_t kRecordHeaderBytes =
    kRecordVersionBytes + kRecordLengthBytes;

/// Bytes of the hash part of the record: its salt and the hash.
constexpr std::size_t kRecordHashBytes = kHashSaltBytes + kPasswordHashBytes;

/// Smallest well-formed record: a version 2 one with no verifier byte, made
/// of header, salt, hash part and checksum.
constexpr std::size_t kRecordMinimumBytes = kRecordHeaderBytes + kSrpSaltBytes +
                                            kRecordHashBytes +
                                            kRecordChecksumBytes;

/// Largest well-formed record: a version 3 one with the longest verifier.
constexpr std::size_t kRecordMaxBytes =
    kRecordMinimumBytes + kRecordIterationsBytes + kSrpVerifierMaxBytes;

/// Bytes read for the stored record. More than the largest known record, so
/// that a longer one of a newer version is still recognised by its version.
constexpr std::size_t kRecordReadBytes = 1024;

static_assert(kRecordReadBytes > kRecordMaxBytes);

/// Name of the health member that tells what is wrong with the record.
constexpr char kRecordHealthName[] = "ble_record";

/// Name of the health member that tells which records the board holds.
constexpr char kAccessHealthName[] = "access";

/// Member telling whether there is a record of the BLE password.
constexpr char kAccessBlePasswordField[] = "ble_password";

/// Member telling whether there is a secret of the access point.
constexpr char kAccessApSecretField[] = "ap_secret";

/// Member telling whether the production saved a network. The card's "wifi"
/// member is a boolean the app reads, so these two live here.
constexpr char kAccessProductionField[] = "wifi_saved_production";

/// Member telling whether the safe image holds a saved network.
constexpr char kAccessSafeCopyField[] = "wifi_saved_safe_copy";

/// Value of that member when a newer firmware wrote the record.
constexpr char kRecordHealthNewer[] = "\"newer_record\"";

/// Failed maintenance sessions tolerated before the channel starts to wait.
constexpr std::uint32_t kBleFailuresBeforeWait = 5;

/// Wait after the first failure past the tolerance (1 min).
constexpr core::Delay<core::ms> kBleBaseWait{60000};

/// Longest wait the channel imposes after repeated failures (60 min).
constexpr core::Delay<core::ms> kBleMaxWait{3600000};

/// Window after a power-on boot in which a password record that is corrupt or
/// of a newer version may be replaced (2 min): the time to reach the board
/// after plugging it in.
constexpr core::Delay<core::ms> kRecoveryWindow{120000};

/// How often a closed BLE looks again for a password (10 s), so that setting
/// the password over Wi-Fi opens it without a restart.
constexpr core::Delay<core::ms> kBleRecheck{10000};

/// Wait before the first new attempt to bring up a BLE stack that failed to
/// start or to advertise (1 s); it doubles after each further failure.
constexpr core::Delay<core::ms> kBleRetryBaseWait{1000};

/// Longest wait between two attempts to bring up a failed BLE stack (30 s).
constexpr core::Delay<core::ms> kBleRetryMaxWait{30000};

/// Checks in a row that find the record gone, corrupt or newer before a BLE
/// that is running is closed. One miss may be a passing fault.
constexpr std::uint32_t kBleMissesBeforeClose = 2;

/// Advertising interval when the channel is off: it does not advertise.
constexpr core::Delay<core::ms> kAdvOffInterval{0};

/// Advertising interval while Wi-Fi is up. The value is to be confirmed in
/// Verifica for the radio coexistence with Wi-Fi.
constexpr core::Delay<core::ms> kAdvSlowInterval{1000};

/// Advertising interval while Wi-Fi is down, so that a phone finds the
/// device quickly. The value is to be confirmed in Verifica for the radio
/// coexistence with Wi-Fi.
constexpr core::Delay<core::ms> kAdvFastInterval{100};

/// Bits in one byte, shared with the core component.
using core::kByteBits;

}  // namespace ble_maint
