// uses-cert: stamp-file GOLD CC59-E4E5-58DF-BF27
/// @file
/// Names of the members and values of the "store" object. They are short.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "radio/image_store_constants.hpp"

namespace radio_health {

/// Name of the part of "radio_extra" that holds the store.
constexpr char kStoreField[] = "store";

/// Member with the state of the store.
constexpr char kStoreStateField[] = "state";

/// Names of the states, in the order of StoreState.
constexpr auto kStoreStateNames =
    std::to_array<std::string_view>({"absent", "valid", "crc_bad"});

/// Names of the images, in the order of BlobId.
constexpr std::array<std::string_view, radio::kStoreBlobCount>
    kStoreImageNames = {"patch", "dab", "fm"};

/// Member with the copy the images come from.
constexpr char kStoreSourceField[] = "source";
/// Names of the copies, in the order of ImageSourceKind.
constexpr auto kStoreSourceNames =
    std::to_array<std::string_view>({"u3", "internal"});
/// Member with the reason the copy on U3 is not used.
constexpr char kStoreReasonField[] = "reason";
/// Names of the reasons, in the order of FallbackReason.
constexpr auto kFallbackReasonNames = std::to_array<std::string_view>(
    {"priority", "not_mounted", "file_missing", "header_bad", "crc_bad",
     "read_failed"});
/// Member with what the first copy to U3 did.
constexpr char kStoreMirrorField[] = "mirror";
/// Names of the outcomes of the copy, in the order of MirrorOutcome.
constexpr auto kMirrorOutcomeNames = std::to_array<std::string_view>(
    {"pending", "copied", "already_there", "no_source", "not_mounted",
     "ota_running", "battery_low", "failed"});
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
