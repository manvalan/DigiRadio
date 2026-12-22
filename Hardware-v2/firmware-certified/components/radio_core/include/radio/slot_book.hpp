// uses-cert: stamp-file GOLD 7234-E4E3-3690-9758
/// @file
/// Which slot of the shelf holds what.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "radio/slide_types.hpp"

namespace radio {

/// Keeps the use of the slots. Not safe between tasks: the shelf locks.
// uses-cert: stamp GOLD 35E6-0232-750E-9070
class SlotBook {
public:
    /// A slot to fill: an unused one, else the picture before the current
    /// one. Nothing when every slot is shown or lent.
    [[nodiscard]] std::optional<SlotNumber> freeSlot() const noexcept;

    /// The slot of the picture on show.
    [[nodiscard]] std::optional<SlotNumber> current() const noexcept;

    /// The slot of the picture shown before, still readable.
    [[nodiscard]] std::optional<SlotNumber> previous() const noexcept;

    /// The number of the last picture put on show.
    [[nodiscard]] SlideId latest() const noexcept;

    /// Makes the slot the current one, under a new number.
    void show(SlotNumber slot) noexcept;

    /// Nothing is on show any more.
    void hide() noexcept;

    /// The slot is about to be overwritten.
    void forget(SlotNumber slot) noexcept;

    /// The slot is lent: it is not filled until given back.
    void lend(SlotNumber slot) noexcept;

    /// One loan of the slot is over.
    void giveBack(SlotNumber slot) noexcept;

private:
    [[nodiscard]] bool isLent(SlotNumber slot) const noexcept;

    std::optional<SlotNumber> current_{};
    std::optional<SlotNumber> previous_{};
    std::array<std::uint8_t, kSlideSlots> loans_{};
    std::uint32_t issued_{0};
};

}  // namespace radio
