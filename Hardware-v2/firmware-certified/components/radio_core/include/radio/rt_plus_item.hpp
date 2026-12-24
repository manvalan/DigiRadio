// uses-cert: stamp-file GOLD BD22-DE60-7707-0040
/// @file
/// Title and artist of what is on air.
#pragma once

#include <optional>

#include "radio/broadcast_text.hpp"

namespace radio {

/// What RT+ tags in the RadioText; absent parts are not tagged.
// uses-cert: stamp GOLD EC52-1300-7390-B372
struct RtPlusItem {
    /// Title of the item.
    std::optional<RadioText> title{};
    /// Artist of the item.
    std::optional<RadioText> artist{};
};

}  // namespace radio
