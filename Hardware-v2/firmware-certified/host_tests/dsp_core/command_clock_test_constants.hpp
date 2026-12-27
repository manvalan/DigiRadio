// uses-cert: stamp-file GOLD DF63-15C2-382F-DD9B
/// @file
/// Durations of the commands the timing tests serve. Values only.
#pragma once

#include <chrono>

namespace dsp::test {

/// A quick command.
constexpr std::chrono::milliseconds kQuickCommand{3};

/// A slow command.
constexpr std::chrono::milliseconds kSlowCommand{40};

}  // namespace dsp::test
