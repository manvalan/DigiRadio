// uses-cert: stamp-file GOLD 925A-0D31-26EB-76C7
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
// uses-cert: stamp GOLD 9EAD-DFEA-6CAE-BDA0
struct SlotRange {
    /// The first slot.
    static constexpr std::size_t kMin = 0;
    /// The last one.
    static constexpr std::size_t kMax = kSlideSlots - 1;
};

/// One slot of the shelf.
using SlotNumber = core::Bounded<std::size_t, SlotRange>;

/// Tag of the number of a published picture.
// uses-cert: stamp GOLD 4EEF-6F3A-D08F-A839
struct SlideIdTag {
    using Rep = std::uint32_t;
};

/// Number of a published picture: from one, growing.
using SlideId = core::Id<SlideIdTag>;

/// The picture on show.
// uses-cert: stamp GOLD 4A2E-4F5F-30F3-174A
struct SlideInfo {
    /// Which one.
    SlideId id{0};
    /// Its format.
    ImageType image{ImageType::Jpeg};
    /// Its bytes.
    core::Size<core::bytes> size{0};
};

/// The buffers of the slots, allocated once. Empty ones mean no slideshow.
// uses-cert: stamp GOLD 35CD-E50A-15BA-718E
struct SlideMemory {
    /// One buffer for each slot.
    std::array<std::span<std::byte>, kSlideSlots> slots{};
};

/// A slot lent to be filled.
// uses-cert: stamp GOLD 8053-723A-39D0-4E24
struct DraftSlot {
    /// Which slot.
    SlotNumber slot{SlotNumber::fixed(0)};
    /// Its buffer.
    std::span<std::byte> bytes{};
};

/// A whole picture that is not published yet.
// uses-cert: stamp GOLD 1F14-475B-A25D-D771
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
