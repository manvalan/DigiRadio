// uses-cert: stamp-file GOLD E847-3167-FF14-2BF4
/// @file
/// Values of the tests of program v6. Values only: no function lives here.
#pragma once

#include <string_view>

namespace dsp::test {

/// Ends of the names of the export files.
constexpr std::string_view kTxSuffix = "_TxBuffer.dat";
constexpr std::string_view kNumBytesSuffix = "_NumBytes.dat";

/// One byte of TxBuffer and one length of NumBytes.
constexpr char kByteToken[] = "0x[0-9A-Fa-f]{2}";
constexpr char kCountToken[] = "[0-9]+";

}  // namespace dsp::test
