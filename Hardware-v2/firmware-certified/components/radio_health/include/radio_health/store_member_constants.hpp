// uses-cert: stamp-file GOLD A203-3EA7-8BFF-D8AE
/// @file
/// Names of the members and values of the "store" object. They are short:
/// the maintenance BLE sends the same text.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "radio/image_store_constants.hpp"

namespace radio_health {

/// Member of the radio object that holds the store.
constexpr char kStoreField[] = "store";

/// Member with the state of the store.
constexpr char kStoreStateField[] = "state";

/// Names of the states, in the order of StoreState.
constexpr auto kStoreStateNames =
    std::to_array<std::string_view>({"absent", "valid", "crc_bad"});

/// Names of the images, in the order of BlobId.
constexpr std::array<std::string_view, radio::kStoreBlobCount>
    kStoreImageNames = {"patch", "dab", "fm"};

/// Member with the bytes of an image.
constexpr char kImageSizeField[] = "size";

/// Member with the CRC-32 of an image.
constexpr char kImageCrcField[] = "crc";

/// Member that marks an image whose CRC differs.
constexpr char kImageOkField[] = "ok";

/// How a CRC-32 is written, and the room for that text and its end.
constexpr char kCrcFormat[] = "0x%08lX";
constexpr std::size_t kCrcTextSize = 11;

}  // namespace radio_health
