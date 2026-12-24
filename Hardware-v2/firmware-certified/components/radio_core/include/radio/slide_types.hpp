// uses-cert: stamp-file GOLD 743A-AC80-7445-44B9
/// @file
/// What the shelf of the pictures holds and hands out.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "core/bounded.hpp"
#include "core/id.hpp"
#include "core/quantity.hpp"
#include "radio/mot_header.hpp"
#include "radio/slide_constants.hpp"

namespace radio {

/// The slots of the shelf.
// uses-cert: stamp GOLD F94D-C916-44AD-6C8E
struct SlotRange {
    /// The first slot.
    static constexpr std::size_t kMin = 0;
    /// The last one.
    static constexpr std::size_t kMax = kSlideSlots - 1;
};

/// One slot of the shelf.
using SlotNumber = core::Bounded<std::size_t, SlotRange>;

/// Tag of the number of a published picture.
// uses-cert: stamp GOLD 06A4-AD80-C4B7-8AF2
struct SlideIdTag {
    using Rep = std::uint32_t;
};

/// Number of a published picture: from one, growing.
using SlideId = core::Id<SlideIdTag>;

/// The picture on show.
// uses-cert: stamp GOLD B42A-F7FD-169F-A3EC
struct SlideInfo {
    /// Which one.
    SlideId id{0};
    /// Its format.
    ImageType image{ImageType::Jpeg};
    /// Its bytes.
    core::Size<core::bytes> size{0};
};

/// The buffers of the slots, allocated once. Empty ones mean no slideshow.
// uses-cert: stamp GOLD BC68-8032-B3D0-2A9C
struct SlideMemory {
    /// One buffer for each slot.
    std::array<std::span<std::byte>, kSlideSlots> slots{};
};

/// A slot lent to be filled.
// uses-cert: stamp GOLD 6313-4DEA-361C-E7E6
struct DraftSlot {
    /// Which slot.
    SlotNumber slot{SlotNumber::fixed(0)};
    /// Its buffer.
    std::span<std::byte> bytes{};
};

/// A whole picture that is not published yet.
// uses-cert: stamp GOLD 845D-F4E5-CFC1-DA05
struct SlideDraft {
    /// The slot that holds it.
    SlotNumber slot{SlotNumber::fixed(0)};
    /// Its format.
    ImageType image{ImageType::Jpeg};
    /// Its bytes.
    core::Size<core::bytes> size{0};
    /// Its ContentName.
    ContentName name{};
    /// When to show it.
    TriggerTime trigger{TriggerAbsent{}};
};

}  // namespace radio
