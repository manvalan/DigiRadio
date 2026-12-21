// uses-cert: stamp-file GOLD D2D7-46F1-E376-8301
/// @file
/// Numbers of the net_shell tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "api/route_paths.hpp"
#include "boot_shell/esp_values.hpp"
#include "net_shell/mdns_constants.hpp"

namespace net_shell_test {

/// Position of the play endpoint among the fakes.
constexpr std::size_t kPlayFake = 3;

/// Position of the seek endpoint among the fakes.
constexpr std::size_t kSeekFake = 4;

/// Position of the audio profile endpoint among the fakes.
constexpr std::size_t kProfileFake = 5;

/// Position of the analog power-on endpoint among the fakes; off, auto on
/// and auto off follow it.
constexpr std::size_t kAnalogOnFake = 6;
constexpr std::size_t kAnalogOffFake = 7;
constexpr std::size_t kAnalogAutoOnFake = 8;
constexpr std::size_t kAnalogAutoOffFake = 9;

/// Endpoint references of the server: one per row but the audio profile,
/// which serves two.
constexpr std::size_t kFakeCount = api::kApiRouteCount - 1;

/// The fake that each row of the route table must reach; the audio profile
/// serves its GET and its PUT rows.
constexpr std::array<std::size_t, api::kApiRouteCount> kFakeOfRow{
    0, 1, 2, 3, 4, 5, 5, 6, 7, 8, 9};

/// Address whose suffix the app writes as "cc4db4".
constexpr net_shell::MacAddress kBoardMac{0x00, 0x04, 0xA3,
                                          0xCC, 0x4D, 0xB4};

/// Address whose suffix bytes need a leading zero.
constexpr net_shell::MacAddress kPaddedMac{0x00, 0x04, 0xA3,
                                           0x0A, 0x00, 0x01};

/// Failure code of a scripted responder call.
constexpr boot_shell::EspCode kMdnsFault = 0x103;

}  // namespace net_shell_test
