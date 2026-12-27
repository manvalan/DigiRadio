// uses-cert: stamp-file GOLD 8C1A-E1C7-E2EC-B982
/// @file
/// Values of the tests of the DAB lists on the radio task.
#pragma once

#include <cstdint>
#include <string_view>

namespace radio_shell_test {

/// The label of every service of the ensemble on radio_test::kFirstChannel:
/// the fake band writes the letter of the channel sixteen times.
constexpr std::string_view kFirstEnsembleLabel = "DDDDDDDDDDDDDDDD";

/// The first and the last service identifier of that ensemble: the fake
/// band puts the channel in the second byte and counts from one.
constexpr std::uint32_t kFirstEnsembleFirstId = 0x0301;
constexpr std::uint32_t kFirstEnsembleLastId = 0x0320;

}  // namespace radio_shell_test
