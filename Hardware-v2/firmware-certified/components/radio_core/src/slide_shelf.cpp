// uses-cert: stamp-file GOLD 2838-E635-D180-7385
/// @file
/// The pictures of the slideshow.

#include "radio/slide_shelf.hpp"

#include <algorithm>
#include <utility>

namespace radio {

namespace {

/// Copies from the offset on, as much as fits; BadArgument past the end.
// uses-cert: stamp GOLD 54A6-A692-B540-D121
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

// uses-cert: stamp GOLD 9025-8226-C6FC-48EE
SlideLease::SlideLease(SlideShelf& shelf, SlotNumber slot,
                       const SlideInfo& info) noexcept
    : shelf_(&shelf), slot_(slot), info_(info)
{
}

// uses-cert: stamp GOLD 4256-A3D9-C559-FB83
SlideLease::SlideLease(SlideLease&& other) noexcept
    : shelf_(std::exchange(other.shelf_, nullptr)),
      slot_(other.slot_),
      info_(other.info_)
{
}

// uses-cert: stamp GOLD DC30-9544-2C18-29B3
SlideLease::~SlideLease()
{
    if (shelf_ != nullptr) {
        shelf_->giveBack(slot_);
    }
}

// uses-cert: stamp GOLD 2D5D-5B1D-707C-69EC
std::span<const std::byte> SlideLease::bytes() const noexcept
{
    return shelf_->memory_.slots[slot_.value()].first(
        static_cast<std::size_t>(info_.size.value()));
}

// uses-cert: stamp GOLD F9FD-150A-1CD9-7234
const SlideInfo& SlideLease::info() const noexcept
{
    return info_;
}

// uses-cert: stamp GOLD 0525-2DC1-A4C4-EAD0
SlideShelf::SlideShelf(const SlideMemory& memory) noexcept : memory_(memory)
{
}

// uses-cert: stamp GOLD BC85-1B03-C7F4-F192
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

// uses-cert: stamp GOLD 7695-333B-4EE1-4DBA
void SlideShelf::publish(const SlideDraft& draft)
{
    const std::scoped_lock lock(mutex_);
    book_.show(draft.slot);
    info_[draft.slot.value()] = {book_.latest(), draft.image, draft.size};
}

// uses-cert: stamp GOLD 9ED4-F0F8-D445-BB01
void SlideShelf::withdraw()
{
    const std::scoped_lock lock(mutex_);
    book_.hide();
}

// uses-cert: stamp GOLD 1AB5-FBAE-5FEA-8DA2
std::optional<SlideInfo> SlideShelf::current() const
{
    const std::scoped_lock lock(mutex_);
    const auto slot = book_.current();
    if (!slot) {
        return std::nullopt;
    }
    return info_[slot->value()];
}

// uses-cert: stamp GOLD CE6F-3747-EC3E-78CC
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

// uses-cert: stamp GOLD A2ED-8AD9-98FA-7343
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

// uses-cert: stamp GOLD 08C1-C00A-521A-C959
void SlideShelf::giveBack(SlotNumber slot)
{
    const std::scoped_lock lock(mutex_);
    book_.giveBack(slot);
}

// uses-cert: stamp GOLD 5CE0-F458-55ED-D850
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
