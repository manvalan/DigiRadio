// uses-cert: stamp-file GOLD 50E0-53CF-C552-FFE0
/// @file
/// The frame of the stored sound records: kind, version, payload and the
/// CRC-32 (little endian) of all the bytes before it. Values only: no
/// function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp {

/// First byte of a record: what it holds.
enum class SoundRecordKind : std::uint8_t {
    Scene = 'S',
    Preset = 'P',
    ActiveSound = 'A',
    Output = 'O',
};

/// Second byte of a record: the version of its payload. A higher one than
/// its kind has was written by a newer firmware. The frame itself never
/// changes. This one is the version of scenes and presets.
constexpr std::uint8_t kRecordVersion = 1;

/// The version of the active state: 2 added its custom forms.
constexpr std::uint8_t kActiveRecordVersion = 2;

/// The oldest version still read.
constexpr std::uint8_t kOldestRecordVersion = 1;

/// Offsets of the kind and of the version.
constexpr std::size_t kRecordKindOffset = 0;
constexpr std::size_t kRecordVersionOffset = 1;

/// Bytes before the payload.
constexpr std::size_t kSoundRecordHeaderBytes = 2;

/// Bytes of the CRC-32 that closes a record.
constexpr std::size_t kRecordCrcBytes = 4;

/// Bytes of a record beside its payload.
constexpr std::size_t kRecordFrameBytes =
    kSoundRecordHeaderBytes + kRecordCrcBytes;

}  // namespace dsp
