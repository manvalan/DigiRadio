// uses-cert: stamp-file GOLD 1B6A-CD5A-925E-2EB6
/// @file
/// Values used by the tests of the stations and of the station list.
#pragma once

#include "core/quantity.hpp"
#include <cstddef>
#include <cstdint>

namespace station_test {

inline constexpr int kSlotBelowRange = 0;
inline constexpr int kLowestSlot = 1;
inline constexpr int kHighestSlot = 20;
inline constexpr int kSlotAboveRange = 21;

inline constexpr char kName[] = "Rai Radio 3";
inline constexpr char kLongestName[] = "abcdefghijklmnopqrstuvwxyz012345";
inline constexpr char kTooLongName[] = "abcdefghijklmnopqrstuvwxyz0123456";

inline constexpr core::Frequency<core::kHz> kLowestFmKhz{87500};
inline constexpr core::Frequency<core::kHz> kHighestFmKhz{108000};
inline constexpr core::Frequency<core::kHz> kFmBelowBandKhz{87450};
inline constexpr core::Frequency<core::kHz> kFmAboveBandKhz{108050};
inline constexpr core::Frequency<core::kHz> kFmOffRasterKhz{87525};

inline constexpr std::uint8_t kLowestDabIndex = 0;
inline constexpr std::uint8_t kHighestDabIndex = 37;
inline constexpr std::uint8_t kDabIndexAboveRange = 38;
inline constexpr std::uint8_t kDabIndex = 12;
inline constexpr std::uint32_t kServiceId = 0x5201;
inline constexpr std::uint32_t kOtherServiceId = 0x5202;
inline constexpr std::uint32_t kComponentId = 7;
inline constexpr std::uint32_t kOtherComponentId = 8;

inline constexpr std::size_t kListCapacity = 20;
/// Spacing of the made-up FM stations of the list tests.
inline constexpr core::Frequency<core::kHz> kListSpacingKhz{100};
inline constexpr std::size_t kFourth = 3;

/// Size of the small lists used to check removal and order.
inline constexpr std::size_t kFewStations = 4;
inline constexpr std::size_t kThird = 2;

/// Stored list with no station: version, count and CRC-32.
inline constexpr std::size_t kEmptyBlobBytes = 6;

/// A version of the stored list that no firmware writes.
inline constexpr std::uint8_t kOtherBlobVersion = 2;

/// One more record than the list holds.
inline constexpr std::uint8_t kCountAboveList = 21;

/// Values no flag, band or name length of a stored record can have.
inline constexpr std::uint8_t kUnknownFlag = 2;
inline constexpr std::uint8_t kNameLengthTooLong = 33;

/// The text that confirms the reset of the station list, and two that do
/// not.
inline constexpr char kConfirmation[] = "erase-stations";
inline constexpr char kShortConfirmation[] = "erase-station";
inline constexpr char kLongConfirmation[] = "erase-stations ";

}  // namespace station_test
