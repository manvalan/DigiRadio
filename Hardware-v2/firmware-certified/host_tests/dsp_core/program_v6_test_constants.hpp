// uses-cert: stamp-file GOLD 15C0-9192-5A86-C4A5
/// @file
/// Values of the tests of program v6. Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace dsp::test {

/// Ends of the names of the export files.
constexpr std::string_view kTxSuffix = "_TxBuffer.dat";
constexpr std::string_view kNumBytesSuffix = "_NumBytes.dat";

/// One byte of TxBuffer and one length of NumBytes.
constexpr char kByteToken[] = "0x[0-9A-Fa-f]{2}";
constexpr char kCountToken[] = "[0-9]+";

/// The C header of the export and, in it, the addresses of the registers
/// that feed and power the S/PDIF transmitter.
constexpr std::string_view kHeaderSuffix = ".h";
constexpr char kSpdifTxInputDefine[] =
    "#define R[0-9]+_SPDIFTX_INPUT_ADDR_[A-Z0-9_]+ +([0-9]+)";
constexpr char kPowerEnableDefine[] =
    "#define R[0-9]+_POWER_ENABLE1_REGISTER_ADDR_[A-Z0-9_]+ +([0-9]+)";

/// Bytes of one control register.
constexpr std::size_t kControlRegisterBytes = 2;

/// SPDIFTX_INPUT: the transmitter sends what the DSP core gives it.
constexpr std::uint16_t kSpdifTxFromCore = 0x0001;

/// TX_PWR, bit 2 of POWER_ENABLE1.
constexpr std::uint16_t kTransmitterPowerBit = 0x0004;

}  // namespace dsp::test
