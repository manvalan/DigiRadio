// uses-cert: stamp-file GOLD 4E17-AA5B-C0F2-D7C0
/// @file
/// Keys and values of the settings the board needs from the BT1058.
#pragma once

namespace bt1058 {

/// Key of the role setting.
constexpr char kKeyModeSetting[] = "MODCFG";
/// Key of the audio input setting.
constexpr char kKeyAuxSetting[] = "AUXCFG";
/// Key of the I2S format setting.
constexpr char kKeyI2sSetting[] = "I2SCFG";

/// Key of the role setting of the firmware without MODCFG.
constexpr char kKeyProfileSetting[] = "PROFILE";

/// The line that makes such a firmware a source: the module restarts by
/// itself after it. The only place the value is written.
constexpr char kAtProfileSetSource[] = "AT+PROFILE=343\r\n";

/// What PROFILE reads on a source, expected back:
/// misurato su scheda 3, 22/12 21:01 UTC: scritto 343, riletto 339.
constexpr char kAtProfileReadSource[] = "339";

/// Role "source".
constexpr char kModeSource[] = "1";
/// Audio input "I2S".
constexpr char kAuxI2s[] = "3";
/// I2S on, slave, 48 kHz, left aligned, one bit of delay, 24 bit.
constexpr char kI2sSlave48k[] = "35";

}  // namespace bt1058
