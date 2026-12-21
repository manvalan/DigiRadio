// uses-cert: stamp-file GOLD 1ECB-1417-93C7-5D6B
/// @file
/// Values used by the tests of the services shell.
#pragma once

#include <cstddef>
#include <array>
#include <cstdint>
#include <string_view>

namespace services_shell_test {

inline constexpr char kKey[] = "stations";
/// The key as the fake NVS files it: namespace, slash, key.
inline constexpr char kStoredKey[] = "dr_svc/stations";
inline constexpr std::size_t kValueBytes = 32;
inline constexpr std::uint8_t kValueByte = 0x5A;

/// IDF calls that wipe a whole namespace or the whole NVS partition. No
/// source of the firmware may name them: dr_svc and the other namespaces
/// lose keys only one by one.
inline constexpr std::array<std::string_view, 3> kWholeEraseCalls{
    "nvs_erase_all", "nvs_flash_erase", "esp_partition_erase_range"};

/// Endings of the files that hold firmware source.
inline constexpr std::array<std::string_view, 2> kSourceEndings{".cpp",
                                                                ".hpp"};

}  // namespace services_shell_test
