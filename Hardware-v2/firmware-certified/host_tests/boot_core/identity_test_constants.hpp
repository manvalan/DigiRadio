// uses-cert: stamp-file GOLD B455-7630-21DF-5FFF
/// @file
/// Values used only by the tests of the application identity.
#pragma once

#include "boot/app_identity.hpp"

namespace boot_test {

/// An EUI-64 as the factory writes it in the EEPROM.
constexpr boot::Eui64 kSampleEui{0x00, 0x04, 0xA3, 0x0B,
                                 0x1C, 0x2D, 0x3E, 0x4F};

/// The serial number of that EUI-64.
constexpr char kSampleSerial[] = "0004A30B1C2D3E4F";

/// What an erased EEPROM reads.
constexpr boot::Eui64 kErasedEui{0xFF, 0xFF, 0xFF, 0xFF,
                                 0xFF, 0xFF, 0xFF, 0xFF};

/// What a memory that does not answer reads.
constexpr boot::Eui64 kZeroEui{};

}  // namespace boot_test
