// uses-cert: stamp-file GOLD B7BF-7D67-2A9E-1C06
/// @file
/// Wall time of one call, for the tests of the waits.
#pragma once

#include <chrono>

namespace dsp_ports::test {

/// How long the call took.
template <typename Call>
// uses-cert: stamp GOLD 79B6-253D-0864-EE7E
std::chrono::steady_clock::duration timed(Call call)
{
    const auto start = std::chrono::steady_clock::now();
    call();
    return std::chrono::steady_clock::now() - start;
}

}  // namespace dsp_ports::test
