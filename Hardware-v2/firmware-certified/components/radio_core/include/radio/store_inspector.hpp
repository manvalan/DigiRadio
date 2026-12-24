// uses-cert: stamp-file GOLD F443-0ECC-B9BB-CAE0
/// @file
/// Reading of the state of the image store. It only reads the flash.
#pragma once

#include <cstdint>
#include <span>

#include "radio/flash_reader.hpp"
#include "radio/image_store_header.hpp"
#include "radio/store_report.hpp"

namespace radio {

/// The header at the start of the store; an error when there is none.
[[nodiscard]] RadioResult<StoreHeader> readStoreHeader(
    const IFlashReader& flash);

/// Reads the header of the store and checks every image against its CRC.
/// The images are read in pieces into scratch, its size being the only RAM
/// the check needs besides the header. A store whose header cannot be read
/// is Absent; an image that cannot be read to its end is not ok.
[[nodiscard]] StoreReport inspectStore(const IFlashReader& flash,
                                       std::span<std::uint8_t> scratch);

}  // namespace radio
