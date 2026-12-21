// uses-cert: stamp-file GOLD 3ED4-D3B2-D2E0-49A4
/// @file
/// Values used only by the tests of the application identity.
#pragma once

#include "boot/app_identity.hpp"

namespace boot_test {

/// An EUI-64 as the factory writes it in the EEPROM.
constexpr boot::Eui64 kSampleEui{0x00, 0x04, 0xA3, 0x0B,
                                 0x1C, 0x2D, 0x3E, 0x4F};

/// The legacy serial number: the six bytes read at address 0xFA.
constexpr char kSampleSerial[] = "A30B1C2D3E4F";

/// The whole EUI-64 as text.
constexpr char kSampleEuiText[] = "0004A30B1C2D3E4F";

/// The legacy serial number when the EEPROM was not read or is blank.
constexpr char kUnreadSerial[] = "unknown";

/// A version as git describe writes it in the app descriptor.
constexpr char kSampleVersion[] = "v2.1-3-gabc1234";

/// The SHA-256 of the sample ELF file.
constexpr boot::ElfSha256 kSampleSha{0x0A, 0xBC, 0x12, 0xEF, 0x99, 0x77};

/// The fw member of the sample version and ELF file.
constexpr char kSampleFw[] = "v2.1-3-gabc1234+0abc12ef";

/// The fw member when the version was not read.
constexpr char kShaOnlyFw[] = "+0abc12ef";

/// What an erased EEPROM reads.
constexpr boot::Eui64 kErasedEui{0xFF, 0xFF, 0xFF, 0xFF,
                                 0xFF, 0xFF, 0xFF, 0xFF};

/// What a memory that does not answer reads.
constexpr boot::Eui64 kZeroEui{};

/// Blank but for one byte: a real identifier.
constexpr boot::Eui64 kAlmostZeroEui{0x00, 0x00, 0x00, 0x00,
                                     0x00, 0x00, 0x00, 0x01};

/// Erased but for one byte: a real identifier.
constexpr boot::Eui64 kAlmostErasedEui{0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0xFE};

/// The serial number of kAlmostZeroEui.
constexpr char kAlmostZeroSerial[] = "000000000001";

/// The serial number of kAlmostErasedEui.
constexpr char kAlmostErasedSerial[] = "FFFFFFFFFFFE";

/// Differs from a blank memory only before the bytes of the serial.
constexpr boot::Eui64 kFirstByteOnlyEui{0x01};

}  // namespace boot_test
