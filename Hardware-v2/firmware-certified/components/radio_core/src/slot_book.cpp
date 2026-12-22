// uses-cert: stamp-file GOLD D4CC-7A8C-19C8-3B97
/// @file
/// Which slot of the shelf holds what.

#include "radio/slot_book.hpp"

namespace radio {

// uses-cert: stamp GOLD F860-3EED-3826-095B
std::optional<SlotNumber> SlotBook::freeSlot() const noexcept
{
    for (std::size_t at = 0; at < kSlideSlots; ++at) {
        const SlotNumber slot = *SlotNumber::make(at);
        if (current_ != slot && previous_ != slot && !isLent(slot)) {
            return slot;
        }
    }
    if (previous_ && !isLent(*previous_)) {
        return previous_;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD CD9A-30FC-534C-6F81
std::optional<SlotNumber> SlotBook::current() const noexcept
{
    return current_;
}

// uses-cert: stamp GOLD FC65-12AA-D9C6-E85A
std::optional<SlotNumber> SlotBook::previous() const noexcept
{
    return previous_;
}

// uses-cert: stamp GOLD 2AD7-BCF5-81D3-C338
SlideId SlotBook::latest() const noexcept
{
    return SlideId{issued_};
}

// uses-cert: stamp GOLD 761C-724C-B957-095C
void SlotBook::show(SlotNumber slot) noexcept
{
    previous_ = current_;
    current_ = slot;
    if (previous_ == current_) {
        previous_.reset();
    }
    ++issued_;
}

// uses-cert: stamp GOLD A465-CD97-3A59-6663
void SlotBook::hide() noexcept
{
    current_.reset();
    previous_.reset();
}

// uses-cert: stamp GOLD 1584-0E7B-D092-7FC7
void SlotBook::forget(SlotNumber slot) noexcept
{
    if (previous_ == slot) {
        previous_.reset();
    }
}

// uses-cert: stamp GOLD ACD6-DF27-B094-95FD
void SlotBook::lend(SlotNumber slot) noexcept
{
    ++loans_[slot.value()];
}

// uses-cert: stamp GOLD 2782-EFBD-F6C1-00A4
void SlotBook::giveBack(SlotNumber slot) noexcept
{
    --loans_[slot.value()];
}

// uses-cert: stamp GOLD C24A-65C1-07EA-AB73
bool SlotBook::isLent(SlotNumber slot) const noexcept
{
    return loans_[slot.value()] != 0;
}

}  // namespace radio
