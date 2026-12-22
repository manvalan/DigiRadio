// uses-cert: stamp-file GOLD 82A7-B7E0-78BA-4170
/// @file
/// Firmware versions of the FSC-BT1058 this firmware knows by name.
#pragma once

#include <cstddef>

namespace bt1058 {

/// Version text of the firmware the board was brought up with.
constexpr char kBtVersionV210[] = "V2.1.0";

/// Version text of the firmware that answers ERROR to AT+MODCFG.
constexpr char kBtVersionV212[] = "V2.1.2";

/// What separates the fields of the +VER line: model, version, date.
constexpr char kBtVersionSeparator = ',';

/// Most bytes kept of the text of an unknown version.
constexpr std::size_t kBtVersionTextMax = 48;

}  // namespace bt1058
