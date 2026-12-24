// uses-cert: stamp-file GOLD D478-4F86-2024-B243
/// @file
/// The "store" member of the radio object, written from the store report.
#pragma once

#include <string>

#include "radio/image_source_choice.hpp"

namespace radio_health {

/// The report as a JSON object: the state of the store, the copy it
/// belongs to and, for the internal copy, why U3 is not used. An absent
/// store holds nothing more; an image holds "ok":false only when its CRC
/// differs. Pure.
[[nodiscard]] std::string renderStoreMember(
    const radio::ImagesReport& images);

}  // namespace radio_health
