// uses-cert: stamp-file GOLD B42F-D2A9-B4AE-C1AD
/// @file
/// The S/PDIF transmitter registers and the values the export v5 downloads.
/// Values only: no function lives here.
#pragma once

#include <array>
#include <cstdint>

namespace dsp {

/// A register and what it must hold.
// uses-cert: stamp GOLD 9A0C-9CD8-B218-D545
struct ExpectedRegister {
    /// Its address.
    std::uint16_t address;
    /// Its value.
    std::uint16_t value;
};

/// POWER_ENABLE1 (TX_PWR), SPDIFTX_INPUT (from the DSP), SPDIF_TX_EN.
constexpr std::array<ExpectedRegister, 3> kSpdifRegisters{{
    {0xF051, 0x0004},
    {0xF1C0, 0x0001},
    {0xF690, 0x0001},
}};

}  // namespace dsp
