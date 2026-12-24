// uses-cert: stamp-file GOLD 8EA6-E37B-AE56-DA85
/// @file
/// The partition table of the guard tests (partitions.csv, and a data store
/// of the Si4684).
#pragma once

#include <cstddef>

#include "esp_partition.h"

namespace recovery_guard_test {

/// One sector of the flash.
inline constexpr std::size_t kSector = 0x1000;

/// Subtypes of the data partitions; none of them is an OTA slot.
inline constexpr auto kDataSubtype = ESP_PARTITION_SUBTYPE_APP_OTA_0;

inline constexpr esp_partition_t kOtaSlot0{
    ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, 0x20000,
    "ota_0"};

inline constexpr esp_partition_t kOtaSlot1{
    ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, 0x420000,
    "ota_1"};

inline constexpr esp_partition_t kNvs{ESP_PARTITION_TYPE_DATA, kDataSubtype,
                                      0x9000, "nvs"};

inline constexpr esp_partition_t kOtaData{ESP_PARTITION_TYPE_DATA,
                                          kDataSubtype, 0x19000, "otadata"};

inline constexpr esp_partition_t kSi4684Store{
    ESP_PARTITION_TYPE_DATA, kDataSubtype, 0x820000, "si4684"};

}  // namespace recovery_guard_test
