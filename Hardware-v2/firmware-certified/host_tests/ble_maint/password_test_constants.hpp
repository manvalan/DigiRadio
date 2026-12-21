// uses-cert: stamp-file GOLD C97B-CF55-8CFF-3375
/// @file
/// Limits of the maintenance password approved by the Architect. They are
/// written here on purpose, apart from the production constants, so that a
/// change of the production limit makes the tests fail.
#pragma once

#include <cstddef>

namespace ble_maint_test {

/// Shortest maintenance password in bytes, as approved.
constexpr std::size_t kApprovedMinPasswordBytes = 12;

/// Longest maintenance password in bytes, as approved.
constexpr std::size_t kApprovedMaxPasswordBytes = 64;

}  // namespace ble_maint_test
