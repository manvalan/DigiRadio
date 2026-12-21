// uses-cert: stamp-file GOLD D271-5681-72F9-8427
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

/// Uptimes around the retry period, and one close to the 32-bit wrap.
inline constexpr std::uint32_t kStartMs = 0;
inline constexpr std::uint32_t kBeforeRetryMs = 4999;
inline constexpr std::uint32_t kRetryMs = 5000;
inline constexpr std::uint32_t kLaterMs = 20000;
inline constexpr std::uint32_t kNearWrapMs = 0xFFFFF000;
inline constexpr std::uint32_t kWrappedEarlyMs = 0x00000387;
inline constexpr std::uint32_t kWrappedDueMs = 0x00000388;

}  // namespace services_shell_test
