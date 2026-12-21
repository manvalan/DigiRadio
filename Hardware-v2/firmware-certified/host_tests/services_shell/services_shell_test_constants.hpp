// uses-cert: stamp-file GOLD 829D-BBF6-C2FC-EC0B
/// @file
/// Values used by the tests of the services shell.
#pragma once

#include <cstddef>
#include <cstdint>

namespace services_shell_test {

inline constexpr char kKey[] = "stations";
/// The key as the fake NVS files it: namespace, slash, key.
inline constexpr char kStoredKey[] = "dr_svc/stations";
inline constexpr std::size_t kValueBytes = 32;
inline constexpr std::uint8_t kValueByte = 0x5A;

}  // namespace services_shell_test
