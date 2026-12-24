// uses-cert: stamp-file GOLD 5A58-73A3-FDC1-E810
/// @file
/// Values of the host tests of recovery_shell.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace recovery_shell_test {

/// Bytes of each fake partition, more than two digest blocks.
constexpr std::size_t kPartitionBytes = 0x4000;

/// A length that ends inside the third block.
constexpr std::size_t kDigestedBytes = 0x2123;

/// Where an operation is made, and how long it is.
constexpr core::Size<core::bytes> kPlace{0x1000};
constexpr core::Size<core::bytes> kPiece{0x2000};

/// The first place past the slot, and the last sector inside it.
constexpr core::Size<core::bytes> kPastSlot{0x400001};
constexpr core::Size<core::bytes> kLastSector{0x3FF000};
constexpr core::Size<core::bytes> kTwoSectors{0x2000};

/// The byte the partitions are filled with.
constexpr std::uint8_t kFill = 0x5A;

/// A subtype that is no OTA slot.
constexpr std::uint8_t kFactorySubtype = 0;

/// Time each network call takes to spoil the deadline.
constexpr core::Delay<core::ms> kSlowStep{100000};

/// Status of a missing file.
constexpr std::uint16_t kNotFoundStatus = 404;

/// Size asked of the buffer in the buffer tests.
constexpr std::size_t kBufferBytes = 64;

/// A stored record no reader takes: a stage past the last one.
constexpr std::uint8_t kUnknownStage = 99;

/// Tries of the stored record.
constexpr std::uint8_t kTries = 2;

/// Length of the upload of the sink tests.
constexpr core::Size<core::bytes> kUploadBytes{1024};

/// The instant the gate is commanded at.
constexpr core::Delay<core::ms> kCommandedAt{1000};

}  // namespace recovery_shell_test

namespace recovery_shell_test {

/// The tries of an installation that fails for good.
constexpr std::size_t kAllTries = 3;

/// Visits that go past the tries of an intact slot.
constexpr std::size_t kVisitsPastTheTries = 5;

/// An instant of the services loop.
constexpr core::Delay<core::ms> kFirstTick{5000};

/// Length of the image sent to the upload route.
constexpr std::size_t kUploadBodyBytes = 64;

}  // namespace recovery_shell_test
