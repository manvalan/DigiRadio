// uses-cert: stamp-file GOLD 3A34-BCC6-2561-6F3F
/// @file
/// Values of the per-board option "ESP32 I2S off". Values only: no function
/// lives here.
#pragma once

#include <cstdint>
#include <string_view>

namespace dsp {

/// SERIAL_BYTE_5_0 as program v5 writes it: SDATA_OUT1 drives BCLK_OUT1 and
/// LRCLK_OUT1 as clock master.
constexpr std::uint16_t kSerialByte50Out1Master = 0x9000;

/// SERIAL_BYTE_5_0 with SDATA_OUT1 as clock slave: its clock pins are inputs
/// (data sheet Table 49), so nothing is driven toward the ESP32.
constexpr std::uint16_t kSerialByte50Out1Slave = 0x2400;

/// NVS namespace of the per-board options, as the legacy firmware wrote it.
constexpr std::string_view kBoardNvsNamespace = "board";

/// NVS key (u8, 1 = off) of the option "ESP32 I2S off".
constexpr std::string_view kEspI2sOffKey = "esp_i2s_off";

/// Names of the value in health and diag: the tokens of the safe image
/// endpoint /api/board/esp-i2s.
constexpr std::string_view kEspI2sOnName = "on";
constexpr std::string_view kEspI2sOffName = "off";

/// Names of the origin of the value in health and diag.
constexpr std::string_view kOriginReadName = "read";
constexpr std::string_view kOriginAbsentName = "absent";
constexpr std::string_view kOriginReadErrorName = "read_error";

}  // namespace dsp
