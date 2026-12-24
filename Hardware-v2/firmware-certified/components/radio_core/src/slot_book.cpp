// uses-cert: stamp-file GOLD 48C4-7445-F45F-04F2
/// @file
/// Which slot of the shelf holds what.

#include "radio/slot_book.hpp"

namespace radio {

// uses-cert: stamp GOLD 0000-C379-2ACD-358C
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

// uses-cert: stamp GOLD 72F5-F9BD-8D3E-1129
std::optional<SlotNumber> SlotBook::current() const noexcept
{
    return current_;
}

// uses-cert: stamp GOLD 0074-1ADA-A013-CB9F
std::optional<SlotNumber> SlotBook::previous() const noexcept
{
    return previous_;
}

// uses-cert: stamp GOLD F3D4-94F1-1FF9-6FA4
SlideId SlotBook::latest() const noexcept
{
    return SlideId{issued_};
}

// uses-cert: stamp GOLD 9709-0831-1CC6-1178
void SlotBook::show(SlotNumber slot) noexcept
{
    previous_ = current_;
    current_ = slot;
    if (previous_ == current_) {
        previous_.reset();
    }
    ++issued_;
}

// uses-cert: stamp GOLD CCE9-DD22-D2D6-E9FD
void SlotBook::hide() noexcept
{
    current_.reset();
    previous_.reset();
}

// uses-cert: stamp GOLD D637-5A2A-D9FC-009F
void SlotBook::forget(SlotNumber slot) noexcept
{
    if (previous_ == slot) {
        previous_.reset();
    }
}

// uses-cert: stamp GOLD 7342-3674-6E29-3198
void SlotBook::lend(SlotNumber slot) noexcept
{
    ++loans_[slot.value()];
}

// uses-cert: stamp GOLD DFDC-97BA-F98A-B869
void SlotBook::giveBack(SlotNumber slot) noexcept
{
    --loans_[slot.value()];
}

// uses-cert: stamp GOLD CCF8-FD17-CB34-3D0C
bool SlotBook::isLent(SlotNumber slot) const noexcept
{
    return loans_[slot.value()] != 0;
}

}  // namespace radio
