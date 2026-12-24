// uses-cert: stamp-file GOLD 26C2-3575-EEFC-668A
/// @file
/// Values that the EEPROM driver tests use. This file holds values only.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace storage_test {

/// Start of a range that lies inside one page.
constexpr std::uint8_t kEepromInPage = 0x22;
/// Page that holds kEepromInPage.
constexpr std::size_t kEepromInPageNumber = 2;
/// Start of a range that runs from one page into the next.
constexpr std::uint8_t kEepromAcross = 0x1E;
/// Start of the second page of that range.
constexpr std::uint8_t kEepromAcrossSecond = 0x20;
/// First protected address.
constexpr std::uint8_t kEepromProtected = 0x80;
/// Start of a range whose last byte is protected.
constexpr std::uint8_t kEepromStraddle = 0x7D;
/// Start of a range that ends with the last writable byte.
constexpr std::uint8_t kEepromLastWritable = 0x7C;
/// Start of a range that runs beyond the device.
constexpr std::uint8_t kEepromNearEnd = 0xFE;

/// What the range reads before a write.
constexpr std::array<std::uint8_t, 4> kEepromBlank{};
/// Bytes to write.
constexpr std::array<std::uint8_t, 4> kEepromData{0x11, 0x22, 0x33, 0x44};
/// The same with only the last byte changed.
constexpr std::array<std::uint8_t, 4> kEepromOneOff{0x11, 0x22, 0x33, 0x45};

/// Frame that writes kEepromOneOff at kEepromInPage.
constexpr std::array<std::uint8_t, 5> kEepromOneOffFrame{
    0x22, 0x11, 0x22, 0x33, 0x45};
/// Frame of the first page of kEepromData written at kEepromAcross.
constexpr std::array<std::uint8_t, 3> kEepromFirstFrame{0x1E, 0x11, 0x22};
/// Frame of its second page.
constexpr std::array<std::uint8_t, 3> kEepromSecondFrame{0x20, 0x33, 0x44};

/// Polls a busy write cycle takes in the tests.
constexpr std::uint32_t kEepromBusyPolls = 3;
/// A write cycle that never ends.
constexpr std::uint32_t kEepromStuck = 100000;

}  // namespace storage_test
