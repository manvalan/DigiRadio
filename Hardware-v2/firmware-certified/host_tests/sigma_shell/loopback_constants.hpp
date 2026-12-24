// uses-cert: stamp-file GOLD 454F-D0C4-58FF-C4C1
/// @file
/// Values of the socket tests.
#pragma once

#include "dsp/net_address.hpp"

namespace sigma_shell::test {

/// The address the tests connect from.
constexpr dsp::Ipv4Address kLoopback{dsp::Ipv4Octets{127, 0, 0, 1}};

}  // namespace sigma_shell::test
