// uses-cert: stamp-file GOLD 33B3-19CB-72FC-21E1
/// @file
/// Buffers for the shelf of the host tests.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

#include "radio/slide_shelf.hpp"
#include "slide_test_constants.hpp"

namespace radio_test {

/// Three small slots.
// uses-cert: stamp GOLD ED72-4BA3-1FE9-F6B2
struct SmallSlots {
    /// The bytes of the slots.
    std::array<std::array<std::byte, kTestSlot>, radio::kSlideSlots> data{};

    /// The slots as the shelf takes them.
    // uses-cert: stamp GOLD 0386-696A-5415-9747
    [[nodiscard]] radio::SlideMemory memory()
    {
        radio::SlideMemory out;
        for (std::size_t at = 0; at < radio::kSlideSlots; ++at) {
            out.slots[at] = data[at];
        }
        return out;
    }
};

/// Fills a claimed slot with one value and publishes it; false when there
/// was no slot.
// uses-cert: stamp GOLD 702D-9157-F954-26B2
inline bool publishFilled(radio::SlideShelf& shelf, std::byte value)
{
    const auto draft = shelf.claimDraft();
    if (!draft) {
        return false;
    }
    std::ranges::fill(draft->bytes.first(kPicture), value);
    radio::SlideDraft whole;
    whole.slot = draft->slot;
    whole.size = core::Size<core::bytes>(kPicture);
    shelf.publish(whole);
    return true;
}

}  // namespace radio_test
