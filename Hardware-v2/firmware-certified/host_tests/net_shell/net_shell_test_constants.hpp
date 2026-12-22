// uses-cert: stamp-file GOLD BC04-2FAC-E2A3-FCB4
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

/// Positions of the station endpoints among the fakes.
constexpr std::size_t kListFake = 6;
constexpr std::size_t kRemoveFake = 7;
constexpr std::size_t kReorderFake = 8;
constexpr std::size_t kResetFake = 9;
constexpr std::size_t kTuneFake = 10;

/// Position of the diagnostics endpoint among the fakes.
constexpr std::size_t kDiagFake = 11;

/// Position of the EEPROM endpoint among the fakes.
constexpr std::size_t kEepromFake = 12;

/// Rows that share their endpoint with the row before them.
constexpr std::size_t kSharedRows = 3;

/// The fake that each row of the route table must reach; the audio profile,
/// the station list and the EEPROM serve two rows each.
constexpr std::array<std::size_t, api::kApiRouteCount> kFakeOfRow{
    0, 1, 2, 3, 4, 5, 5, 6, 6, 7, 8, 9, 10, 11, 12, 12};

/// Address whose suffix the app writes as "cc4db4".
constexpr net_shell::MacAddress kBoardMac{0x00, 0x04, 0xA3,
                                          0xCC, 0x4D, 0xB4};

/// Address whose suffix bytes need a leading zero.
constexpr net_shell::MacAddress kPaddedMac{0x00, 0x04, 0xA3,
                                           0x0A, 0x00, 0x01};

/// Failure code of a scripted responder call.
constexpr boot_shell::EspCode kMdnsFault = 0x103;

}  // namespace net_shell_test
