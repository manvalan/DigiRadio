// uses-cert: stamp-file GOLD C21E-DA3E-E3C6-13C5
/// @file
/// The pictures of the slideshow, safe between tasks.
#pragma once

#include <array>
#include <cstddef>
#include <mutex>
#include <optional>
#include <span>

#include "radio/radio_error.hpp"
#include "radio/slide_types.hpp"
#include "radio/slot_book.hpp"

namespace radio {

class SlideShelf;

/// A read loan of the picture on show: its bytes do not change until the
/// lease is destroyed. The shelf must outlive it.
// uses-cert: stamp GOLD 5E02-15F3-FD60-28FD
class SlideLease {
public:
    /// Takes over the loan.
    SlideLease(SlideLease&& other) noexcept;
    /// A loan is given back once: no copy.
    SlideLease(const SlideLease&) = delete;
    /// No copy.
    SlideLease& operator=(const SlideLease&) = delete;
    /// No reassignment either.
    SlideLease& operator=(SlideLease&&) = delete;
    /// Gives the slot back.
    ~SlideLease();

    /// The picture.
    [[nodiscard]] std::span<const std::byte> bytes() const noexcept;

    /// Which picture it is.
    [[nodiscard]] const SlideInfo& info() const noexcept;

private:
    friend class SlideShelf;

    SlideLease(SlideShelf& shelf, SlotNumber slot,
               const SlideInfo& info) noexcept;

    SlideShelf* shelf_;
    SlotNumber slot_;
    SlideInfo info_;
};

/// Three slots, one on show. One task fills and publishes; any task reads.
// uses-cert: stamp GOLD 8FAE-B14F-F92F-1DE4
class SlideShelf {
public:
    /// The buffers must outlive the shelf.
    explicit SlideShelf(const SlideMemory& memory) noexcept;

    /// A slot to fill, only for the writing task; its old picture can no
    /// longer be read. Nothing without a buffer or a free slot.
    [[nodiscard]] std::optional<DraftSlot> claimDraft();

    /// Puts the filled slot on show, under a new number.
    void publish(const SlideDraft& draft);

    /// Takes every picture off show; a lease keeps its bytes.
    void withdraw();

    /// The picture on show.
    [[nodiscard]] std::optional<SlideInfo> current() const;

    /// Copies the picture from the offset on, as much as fits, and says how
    /// much. BadArgument when the picture is gone or the offset is past it.
    [[nodiscard]] RadioResult<core::Size<core::bytes>> read(
        SlideId id, core::Size<core::bytes> offset,
        std::span<std::byte> out) const;

    /// Lends the picture on show, nothing when there is none.
    [[nodiscard]] std::optional<SlideLease> lease();

private:
    friend class SlideLease;

    void giveBack(SlotNumber slot);

    /// The bytes of the picture, on show now or just before. Under the
    /// lock.
    [[nodiscard]] std::optional<std::span<const std::byte>> bytesOf(
        SlideId id) const;

    SlideMemory memory_;
    mutable std::mutex mutex_;
    SlotBook book_{};
    std::array<SlideInfo, kSlideSlots> info_{};
};

}  // namespace radio
