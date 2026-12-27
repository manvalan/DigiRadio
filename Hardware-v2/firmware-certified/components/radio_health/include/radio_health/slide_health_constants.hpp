// uses-cert: stamp-file GOLD D2E9-B5F0-4988-F36F
/// @file
/// Names of the members and values of the "radio_slides" object.
#pragma once

#include <array>
#include <string_view>

namespace radio_health {

/// Name of the section. Its own section, not a member of "radio": the
/// radio object at its longest leaves no room for it.
constexpr char kSlidesSectionName[] = "radio_slides";

/// Member with where the pictures are kept.
constexpr char kSlidesMemoryField[] = "memory";

/// Member with the pictures received whole and handed on to be shown.
constexpr char kSlidesShownField[] = "shown";

/// Member with the data groups refused: broken, not of a picture or
/// without a slot, so also those of a picture too big or of no memory.
constexpr char kSlidesDroppedField[] = "dropped";

/// Names of SlideMemoryState, in order.
constexpr auto kSlideMemoryNames =
    std::to_array<std::string_view>({"psram", "none"});

}  // namespace radio_health
