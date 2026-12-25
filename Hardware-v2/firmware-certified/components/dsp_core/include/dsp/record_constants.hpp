// uses-cert: stamp-file GOLD 839F-6B6A-F8FE-CFC7
/// @file
/// The frame of the stored sound records: kind, version, payload and the
/// CRC-32 (little endian) of all the bytes before it. Values only: no
/// function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp {

/// First byte of a record: what it holds.
enum class RecordKind : std::uint8_t {
    Scene = 'S',
    Preset = 'P',
    ActiveSound = 'A',
};

/// Second byte of a record: the version of its payload. A higher one was
/// written by a newer firmware. The frame itself never changes.
constexpr std::uint8_t kRecordVersion = 1;

/// Offsets of the kind and of the version.
constexpr std::size_t kRecordKindOffset = 0;
constexpr std::size_t kRecordVersionOffset = 1;

/// Bytes before the payload.
constexpr std::size_t kRecordHeaderBytes = 2;

/// Bytes of the CRC-32 that closes a record.
constexpr std::size_t kRecordCrcBytes = 4;

/// Bytes of a record beside its payload.
constexpr std::size_t kRecordFrameBytes =
    kRecordHeaderBytes + kRecordCrcBytes;

}  // namespace dsp
