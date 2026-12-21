// uses-cert: stamp-file GOLD 3C8E-2A20-D010-1576
/// @file
/// Values of the FSC-BT1058 AT interface: the lines the board sends and the
/// limits of the device name. Everything here is a fact of the module or of
/// its use in the board, kept apart from the code that sends it.
#pragma once

#include <cstddef>

namespace bt1058 {

/// Longest device name in bytes.
constexpr std::size_t kBtNameMaxBytes = 31;

/// First and last character of the printable ASCII range of a name.
constexpr char kBtFirstPrintable = ' ';
constexpr char kBtLastPrintable = '~';

/// Character that ends the name in the AT line, so a name must not hold it.
constexpr char kBtFieldSeparator = ',';

/// End of every AT line.
constexpr char kBtLineEnd[] = "\r\n";

/// Lines without arguments, with the line end.
constexpr char kAtPing[] = "AT\r\n";
constexpr char kAtVersion[] = "AT+VER\r\n";
constexpr char kAtAddress[] = "AT+ADDR\r\n";
constexpr char kAtNameGet[] = "AT+NAME\r\n";
constexpr char kAtModeGet[] = "AT+MODCFG\r\n";
constexpr char kAtAuxGet[] = "AT+AUXCFG\r\n";
constexpr char kAtI2sGet[] = "AT+I2SCFG\r\n";
constexpr char kAtPairOn[] = "AT+PAIR=1\r\n";
constexpr char kAtPairOff[] = "AT+PAIR=0\r\n";
constexpr char kAtA2dpStatus[] = "AT+A2DPSTAT\r\n";
constexpr char kAtA2dpDisconnect[] = "AT+A2DPDISC\r\n";
constexpr char kAtA2dpAudioOn[] = "AT+A2DPAUDIO=1\r\n";
constexpr char kAtA2dpAudioOff[] = "AT+A2DPAUDIO=0\r\n";
constexpr char kAtReboot[] = "AT+REBOOT\r\n";

/// Settings the board needs, as the legacy driver sent them and as the
/// module manual is still to confirm: MODCFG 1 (source), AUXCFG 3 (I2S
/// input), I2SCFG 35 (slave, 48 kHz, left aligned, 1 bit delay, 24 bit).
constexpr char kAtModeSetSource[] = "AT+MODCFG=1\r\n";
constexpr char kAtAuxSetI2s[] = "AT+AUXCFG=3\r\n";
constexpr char kAtI2sSetSlave48k[] = "AT+I2SCFG=35\r\n";

/// Start of the name line, and the two endings that say whether the module
/// adds the end of its address to the name.
constexpr char kAtNameSetPrefix[] = "AT+NAME=";
constexpr char kAtNameNoSuffix[] = ",0\r\n";
constexpr char kAtNameMacSuffix[] = ",1\r\n";

}  // namespace bt1058
