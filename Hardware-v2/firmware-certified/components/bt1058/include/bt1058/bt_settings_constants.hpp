// uses-cert: stamp-file GOLD 8D5D-48B9-00D0-1ACB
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
/// itself after it. The only place the value is written, and it is also the
/// value expected back. DA CONFERMARE su scheda 3 (343, 203 or 331).
constexpr char kAtProfileSetSource[] = "AT+PROFILE=343\r\n";

/// Role "source".
constexpr char kModeSource[] = "1";
/// Audio input "I2S".
constexpr char kAuxI2s[] = "3";
/// I2S on, slave, 48 kHz, left aligned, one bit of delay, 24 bit.
constexpr char kI2sSlave48k[] = "35";

}  // namespace bt1058
