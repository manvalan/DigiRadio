// uses-cert: stamp-file GOLD 6B36-9DD1-4718-893A
/// @file
/// Gains of the way back from a change of scene that failed. Values only: no
/// function lives here. All in tenths of a dB.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace dsp::test {

/// Radio falling, failed at step ten: the gain of step nine written again,
/// then up to unity.
constexpr std::array<std::int32_t, 10> kTenthsBackFromHalfFall{
    -261, -232, -203, -174, -145, -116, -87, -58, -29, 0};

/// Radio falling, failed at step one: the gain it had, written again, then
/// the glide of no way.
constexpr std::array<std::int32_t, 3> kTenthsFirstFallAndBack{-29, 0, 0};

/// Every gain of the glide from unity to closed.
constexpr std::array<std::int32_t, 27> kTenthsFallToClosed{-29, -58, -87,
    -116, -145, -174, -203, -232, -261, -290, -320, -350, -380, -410, -440,
    -470, -500, -530, -560, -590, -620, -650, -680, -710, -740, -770, -800};

/// Radio falling, failed at its last step.
constexpr std::array<std::int32_t, 27> kTenthsBackFromLastFall{-770, -741,
    -712, -683, -654, -625, -596, -567, -538, -509, -480, -450, -420, -390,
    -360, -330, -300, -270, -240, -210, -180, -150, -120, -90, -60, -30, 0};

/// Bluetooth rising, failed at step ten.
constexpr std::array<std::int32_t, 10> kTenthsBackFromHalfRise{
    -539, -568, -597, -626, -655, -684, -713, -742, -771, -800};

/// Bluetooth rising, failed at step one.
constexpr std::array<std::int32_t, 3> kTenthsFirstRiseAndBack{
    -771, -800, -800};

/// Bluetooth rising, failed at its last step.
constexpr std::array<std::int32_t, 27> kTenthsBackFromLastRise{-30, -59,
    -88, -117, -146, -175, -204, -233, -262, -291, -320, -350, -380, -410,
    -440, -470, -500, -530, -560, -590, -620, -650, -680, -710, -740, -770,
    -800};

/// The two steps of the glide of the ESP32 output.
constexpr std::size_t kOutputGlideFirstStep = 1;
constexpr std::size_t kOutputGlideLastStep = 2;

/// Words of the ESP32 output failed at its first step and at its last.
constexpr std::array<std::int32_t, 3> kTenthsOutputFirstAndBack{-30, 0, 0};
constexpr std::array<std::int32_t, 4> kTenthsOutputLastAndBack{
    -30, -60, -30, 0};

/// The step of the glide of the way back that fails at its second attempt.
constexpr std::size_t kWayBackFailedStep = 4;

/// Words of the radio cell when the way back fails at that step and is
/// tried again.
constexpr std::array<std::int32_t, 22> kTenthsTwoWaysBack{-29, -58, -87,
    -116, -145, -174, -203, -232, -261, -290, -261, -232, -203, -174, -145,
    -174, -145, -116, -87, -58, -29, 0};

}  // namespace dsp::test
