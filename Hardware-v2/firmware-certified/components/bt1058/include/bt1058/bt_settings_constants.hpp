// uses-cert: stamp-file GOLD 59C3-8DCE-65E3-5CE8
/// @file
/// Keys and values of the settings the board needs from the BT1058.
#pragma once

#include <cstddef>

namespace bt1058 {

/// Key of the role setting.
constexpr char kKeyModeSetting[] = "MODCFG";
/// Key of the audio input setting.
constexpr char kKeyAuxSetting[] = "AUXCFG";
/// Key of the I2S format setting.
constexpr char kKeyI2sSetting[] = "I2SCFG";

/// Key of the role setting of the firmware without MODCFG.
constexpr char kKeyProfileSetting[] = "PROFILE";

/// The line that makes such a firmware a source: it takes effect with
/// AT+REBOOT. The only place the value is written.
constexpr char kAtProfileSetSource[] = "AT+PROFILE=343\r\n";

/// What PROFILE reads on a source, expected back:
/// misurato su scheda 3, 22/12 21:01 UTC: scritto 343, riletto 339.
constexpr char kAtProfileReadSource[] = "339";

/// Most bytes kept of a value of PROFILE.
constexpr std::size_t kBtProfileValueMax = 16;

/// Role "source".
constexpr char kModeSource[] = "1";
/// Audio input "I2S".
constexpr char kAuxI2s[] = "3";
/// I2S on, slave, 48 kHz, left aligned, one bit of delay, 24 bit.
constexpr char kI2sSlave48k[] = "35";

}  // namespace bt1058
