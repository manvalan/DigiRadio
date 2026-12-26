// uses-cert: stamp-file GOLD 9572-FB6C-135F-A13E
/// @file
/// Host stand-in for the part of esp_partition.h that the recovery flash
/// adapter uses. The test that links the adapter defines the functions.
#pragma once

#include <cstddef>
#include <cstdint>

#include "idf_stub_constants.hpp"

/// Code of a call, as in esp_err.h.
using esp_err_t = int;

/// A call that worked.
inline constexpr esp_err_t ESP_OK = 0;

/// Kind of a partition.
enum esp_partition_type_t {
    ESP_PARTITION_TYPE_APP,
    ESP_PARTITION_TYPE_DATA
};

/// Subtype of a partition.
enum esp_partition_subtype_t {
    ESP_PARTITION_SUBTYPE_APP_OTA_0 = idf_stub::kOta0Subtype,
    ESP_PARTITION_SUBTYPE_APP_OTA_1
};

/// One entry of the partition table.
// uses-cert: stamp GOLD A2AE-C700-8E1E-E484
struct esp_partition_t {
    /// Kind.
    esp_partition_type_t type;
    /// Subtype.
    esp_partition_subtype_t subtype;
    /// Where it starts.
    std::uint32_t address;
    /// Name in the table.
    char label[idf_stub::kLabelBytes];
    /// Ranges erased through this entry.
    mutable std::size_t erases = 0;
    /// Ranges written through this entry.
    mutable std::size_t writes = 0;
};

/// The first partition of the type and subtype.
const esp_partition_t* esp_partition_find_first(
    esp_partition_type_t type, esp_partition_subtype_t subtype,
    const char* label);

/// Erases a range.
esp_err_t esp_partition_erase_range(const esp_partition_t* partition,
                                    std::size_t offset, std::size_t size);

/// Writes a range.
esp_err_t esp_partition_write(const esp_partition_t* partition,
                              std::size_t offset, const void* data,
                              std::size_t size);

/// Digest of the image of the partition.
esp_err_t esp_partition_get_sha256(const esp_partition_t* partition,
                                   std::uint8_t* digest);
