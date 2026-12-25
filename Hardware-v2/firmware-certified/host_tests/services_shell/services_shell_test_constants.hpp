// uses-cert: stamp-file GOLD 9950-105F-35A6-0174
/// @file
/// Values used by the tests of the services shell.
#pragma once


#include <cstddef>
#include <array>
#include <cstdint>
#include <string_view>

namespace services_shell_test {

/// The key as the fake NVS files it: namespace, slash, key.
inline constexpr char kStoredKey[] = "dr_svc/stations";
inline constexpr std::size_t kValueBytes = 32;
inline constexpr std::uint8_t kValueByte = 0x5A;

/// IDF calls that wipe a whole namespace or the whole NVS partition. No
/// source of the firmware may name them: dr_svc and the other namespaces
/// lose keys only one by one.
inline constexpr std::array<std::string_view, 3> kWholeEraseCalls{
    "nvs_erase_all", "nvs_flash_erase", "esp_partition_erase_range"};

/// The one source that may erase a range: the installer of the recovery
/// image, whose adapter changes nothing but an OTA slot.
inline constexpr std::string_view kRangeEraseCall =
    "esp_partition_erase_range";
inline constexpr std::string_view kRangeEraseSource =
    "idf_recovery_flash_api.cpp";

/// What that source must name, to keep the erase off the data partitions.
inline constexpr std::string_view kRangeEraseGuard =
    "ESP_PARTITION_TYPE_APP";

/// Endings of the files that hold firmware source.
inline constexpr std::array<std::string_view, 2> kSourceEndings{".cpp",
                                                                ".hpp"};

/// Rounds each task of the concurrency test of the station store makes.
inline constexpr std::size_t kConcurrentRounds = 500;

/// Uptimes around the retry period, and one close to the 32-bit wrap.

}  // namespace services_shell_test
