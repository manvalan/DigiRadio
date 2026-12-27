// uses-cert: stamp-file GOLD 0180-ED9F-F7C0-588C
/// @file
/// Timing and names of the BOOT button after the boot. Values only.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "boot/boot_constants.hpp"
#include "core/quantity.hpp"

namespace button {

/// A level is believed when the opposite edge does not come for this long.
constexpr core::Delay<core::ms> kButtonStable{40};

/// Shortest press that is a touch.
constexpr core::Delay<core::ms> kTapMin{50};

/// A press this long or longer is no touch any more.
constexpr core::Delay<core::ms> kTapMax{1000};

/// Shortest long press: it asks the light sleep (tasto-lungo-sonno.md).
/// Three seconds until Michele has tried it on the board.
constexpr core::Delay<core::ms> kLongPress{3000};

static_assert(kTapMin > kButtonStable,
              "a touch must be longer than the bounce it is told from");
static_assert(kTapMax < kLongPress, "a touch is not a long press");
// The hold that picks the safe image is ten times a touch at least: no
// press of the recovery can ever be read as a touch.
static_assert(kTapMax < boot::kRecoveryHold,
              "a recovery hold is never a touch");

/// Edges the interrupt can hold between two rounds of the reader.
constexpr std::size_t kEdgeSlots = 16;

static_assert((kEdgeSlots & (kEdgeSlots - 1)) == 0,
              "the free-running indices of the ring need a power of two");

/// Name of the health member of the button.
constexpr char kButtonSectionName[] = "button";

/// Member of the health card: what the last touch did.
constexpr char kLastToggleField[] = "last";

/// Member of the health card: whether touches are read.
constexpr char kArmedField[] = "armed";

/// Member of the health card: times edges were lost.
constexpr char kOverflowsField[] = "overflows";

/// Words of ToggleOutcome, in its order. A refusal says the same word as
/// the refusal of the analog domain.
constexpr auto kToggleWords = std::to_array<std::string_view>(
    {"none", "turned_off", "turned_on", "ota", "restart_pending",
     "failed", "battery_critical", "woke", "sound_held"});

}  // namespace button
