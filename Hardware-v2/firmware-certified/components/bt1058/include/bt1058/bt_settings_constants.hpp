// uses-cert: stamp-file GOLD 2324-D397-29FB-D57D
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

/// Role "source".
constexpr char kModeSource[] = "1";
/// Audio input "I2S".
constexpr char kAuxI2s[] = "3";
/// I2S on, slave, 48 kHz, left aligned, one bit of delay, 24 bit.
constexpr char kI2sSlave48k[] = "35";

}  // namespace bt1058
