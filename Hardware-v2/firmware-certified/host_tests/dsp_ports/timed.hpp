// uses-cert: stamp-file GOLD 9F83-AB7B-0A3B-C80C
/// @file
/// Wall time of one call, for the tests of the waits.
#pragma once

#include <chrono>

namespace dsp_ports::test {

/// How long the call took.
template <typename Call>
// uses-cert: stamp GOLD 5D68-0B62-9AFC-E07D
std::chrono::steady_clock::duration timed(Call call)
{
    const auto start = std::chrono::steady_clock::now();
    call();
    return std::chrono::steady_clock::now() - start;
}

}  // namespace dsp_ports::test
