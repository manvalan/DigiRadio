// uses-cert: stamp-file GOLD 84A0-5AE0-F8C1-2CA1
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
// uses-cert: stamp GOLD 93C3-A1F2-DF8A-C006
struct SmallSlots {
    /// The bytes of the slots.
    std::array<std::array<std::byte, kTestSlot>, radio::kSlideSlots> data{};

    /// The slots as the shelf takes them.
    // uses-cert: stamp GOLD DE2F-9526-202A-923B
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
// uses-cert: stamp GOLD 06A9-33B9-C7F9-574F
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
