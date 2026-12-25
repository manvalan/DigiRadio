// uses-cert: stamp-file GOLD F213-2CA2-6AB1-9E82
/// @file
/// Timing and names of the BOOT button after the boot. Values only.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "core/quantity.hpp"

namespace button {

/// A level is believed when the opposite edge does not come for this long.
constexpr core::Delay<core::ms> kButtonStable{40};

/// Shortest press that is a touch.
constexpr core::Delay<core::ms> kTapMin{50};

/// A press this long or longer is no touch any more.
constexpr core::Delay<core::ms> kTapMax{1000};

/// Shortest long press.
constexpr core::Delay<core::ms> kLongPress{15000};

static_assert(kTapMin > kButtonStable,
              "a touch must be longer than the bounce it is told from");
static_assert(kTapMax < kLongPress, "a touch is not a long press");

/// Edges the interrupt can hold between two rounds of the reader.
constexpr std::size_t kEdgeSlots = 16;

static_assert((kEdgeSlots & (kEdgeSlots - 1)) == 0,
              "the free-running indices of the ring need a power of two");

/// Name of the health member of the button.
constexpr char kButtonSectionName[] = "button";

/// Member of the health card: what the last touch did.
constexpr char kLastToggleField[] = "last";

/// Member of the health card: times edges were lost.
constexpr char kOverflowsField[] = "overflows";

/// Words of ToggleOutcome, in its order. A refusal says the same word as
/// the refusal of the analog domain.
constexpr auto kToggleWords = std::to_array<std::string_view>(
    {"none", "turned_off", "turned_on", "ota", "restart_pending",
     "failed"});

}  // namespace button
