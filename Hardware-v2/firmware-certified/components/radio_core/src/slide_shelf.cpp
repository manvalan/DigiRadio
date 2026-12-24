// uses-cert: stamp-file GOLD FF2F-2FD6-9E80-A91E
/// @file
/// The pictures of the slideshow.

#include "radio/slide_shelf.hpp"

#include <algorithm>
#include <utility>

namespace radio {

namespace {

/// Copies from the offset on, as much as fits; BadArgument past the end.
// uses-cert: stamp GOLD E295-EB7E-4769-5C7B
RadioResult<core::Size<core::bytes>> copyFrom(
    std::span<const std::byte> bytes, core::Size<core::bytes> offset,
    std::span<std::byte> out) noexcept
{
    const auto from = static_cast<std::size_t>(offset.value());
    if (offset.value() < 0 || from > bytes.size()) {
        return std::unexpected(RadioError::BadArgument);
    }
    const std::size_t count = std::min(bytes.size() - from, out.size());
    std::ranges::copy(bytes.subspan(from, count), out.begin());
    return core::Size<core::bytes>(static_cast<std::int64_t>(count));
}

}  // namespace

// uses-cert: stamp GOLD 1B31-FA92-ACA5-836F
SlideLease::SlideLease(SlideShelf& shelf, SlotNumber slot,
                       const SlideInfo& info) noexcept
    : shelf_(&shelf), slot_(slot), info_(info)
{
}

// uses-cert: stamp GOLD 7A7E-1D0C-0724-AE55
SlideLease::SlideLease(SlideLease&& other) noexcept
    : shelf_(std::exchange(other.shelf_, nullptr)),
      slot_(other.slot_),
      info_(other.info_)
{
}

// uses-cert: stamp GOLD 2999-8825-E515-312E
SlideLease::~SlideLease()
{
    if (shelf_ != nullptr) {
        shelf_->giveBack(slot_);
    }
}

// uses-cert: stamp GOLD 9D69-5E67-1A26-BA27
std::span<const std::byte> SlideLease::bytes() const noexcept
{
    return shelf_->memory_.slots[slot_.value()].first(
        static_cast<std::size_t>(info_.size.value()));
}

// uses-cert: stamp GOLD 18FB-4AB8-5CDA-BB67
const SlideInfo& SlideLease::info() const noexcept
{
    return info_;
}

// uses-cert: stamp GOLD 22A5-77F4-6A17-780C
SlideShelf::SlideShelf(const SlideMemory& memory) noexcept : memory_(memory)
{
}

// uses-cert: stamp GOLD 0C70-FEE6-B4D3-2FD6
std::optional<DraftSlot> SlideShelf::claimDraft()
{
    const std::scoped_lock lock(mutex_);
    const auto slot = book_.freeSlot();
    if (!slot || memory_.slots[slot->value()].empty()) {
        return std::nullopt;
    }
    book_.forget(*slot);
    return DraftSlot{*slot, memory_.slots[slot->value()]};
}

// uses-cert: stamp GOLD BC23-5DAA-28FD-D161
void SlideShelf::publish(const SlideDraft& draft)
{
    const std::scoped_lock lock(mutex_);
    book_.show(draft.slot);
    info_[draft.slot.value()] = {book_.latest(), draft.image, draft.size};
}

// uses-cert: stamp GOLD C4C9-0F6D-99FD-89BE
void SlideShelf::withdraw()
{
    const std::scoped_lock lock(mutex_);
    book_.hide();
}

// uses-cert: stamp GOLD B75F-9F62-7BDE-1965
std::optional<SlideInfo> SlideShelf::current() const
{
    const std::scoped_lock lock(mutex_);
    const auto slot = book_.current();
    if (!slot) {
        return std::nullopt;
    }
    return info_[slot->value()];
}

// uses-cert: stamp GOLD 7068-D4F8-0982-FA93
RadioResult<core::Size<core::bytes>> SlideShelf::read(
    SlideId id, core::Size<core::bytes> offset,
    std::span<std::byte> out) const
{
    const std::scoped_lock lock(mutex_);
    const auto bytes = bytesOf(id);
    if (!bytes) {
        return std::unexpected(RadioError::BadArgument);
    }
    return copyFrom(*bytes, offset, out);
}

// uses-cert: stamp GOLD 0CBC-D14D-B816-4423
std::optional<SlideLease> SlideShelf::lease()
{
    const std::scoped_lock lock(mutex_);
    const auto slot = book_.current();
    if (!slot) {
        return std::nullopt;
    }
    book_.lend(*slot);
    return SlideLease(*this, *slot, info_[slot->value()]);
}

// uses-cert: stamp GOLD F0AD-3F79-9738-E755
void SlideShelf::giveBack(SlotNumber slot)
{
    const std::scoped_lock lock(mutex_);
    book_.giveBack(slot);
}

// uses-cert: stamp GOLD 8A33-D166-5CB7-E6B9
std::optional<std::span<const std::byte>> SlideShelf::bytesOf(
    SlideId id) const
{
    for (const auto& slot : {book_.current(), book_.previous()}) {
        if (slot && info_[slot->value()].id == id) {
            return memory_.slots[slot->value()].first(
                static_cast<std::size_t>(
                    info_[slot->value()].size.value()));
        }
    }
    return std::nullopt;
}

}  // namespace radio
