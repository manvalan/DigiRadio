// uses-cert: stamp-file GOLD 5A7B-735C-1C1D-110F
/// @file
/// Values of the socket tests.
#pragma once

#include "dsp/net_address.hpp"

namespace sigma_shell::test {

/// The address the tests connect from.
constexpr dsp::Ipv4Address kLoopback{dsp::Ipv4Octets{127, 0, 0, 1}};

}  // namespace sigma_shell::test
