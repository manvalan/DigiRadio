// uses-cert: stamp-file GOLD FC61-2B44-AFF0-BDD9
/// @file
/// Values of the search of the speakers of the BT1058: the lines, as
/// measured on the modules V2.1.0 and V2.1.2, and the limits.
#pragma once

#include <cstddef>
#include <cstdint>

namespace bt1058 {

/// Key of the lines of a search, and of its last line.
constexpr char kKeyScan[] = "SCAN";

/// Value of the line that ends a search, and a list of pairings.
constexpr char kListEnd[] = "E";

/// What separates the fields of a line of a list.
constexpr char kListSeparator = ',';

/// Digits of an address as the module writes it.
constexpr std::size_t kBtMacDigits = 12;

/// Digits of one byte of an address.
constexpr std::size_t kBtDigitsPerByte = 2;

/// Base of those digits, and the digits in order.
constexpr int kHexBase = 16;
constexpr int kDecimalBase = 10;
constexpr char kHexDigits[] = "0123456789ABCDEF";

/// Weakest and strongest signal a line may tell, in dBm.
constexpr int kBtRssiMin = -127;
constexpr int kBtRssiMax = 20;

/// Start of the line that connects a speaker.
constexpr char kAtConnectPrefix[] = "AT+A2DPCONN=";

/// Starts and stops the search, as measured: no time is given to the
/// module, the radio stops it.
constexpr char kAtScanStart[] = "AT+SCAN=1\r\n";
constexpr char kAtScanStop[] = "AT+SCAN=0\r\n";

/// Time the radio listens beyond the seconds asked, in ms.
constexpr std::uint32_t kBtScanTailMs = 3000;

/// Most speakers a search keeps.
constexpr std::size_t kBtScanListMax = 16;

}  // namespace bt1058
