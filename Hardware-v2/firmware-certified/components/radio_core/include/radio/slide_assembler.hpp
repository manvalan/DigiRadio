// uses-cert: stamp-file GOLD 54D8-A78C-A8B0-BC12
/// @file
/// Puts together the body of one picture in a slot of the shelf.
#pragma once

#include <optional>

#include "radio/mot_header.hpp"
#include "radio/mot_object.hpp"
#include "radio/msc_group.hpp"
#include "radio/radio_error.hpp"
#include "radio/slide_shelf.hpp"
#include "radio/slide_types.hpp"

namespace radio {

/// One MOT object at a time, written where it will be published from.
/// Only for the radio task.
// uses-cert: stamp GOLD E0F8-1B2F-3A6A-0263
class SlideAssembler {
public:
    /// The shelf must outlive the assembler.
    explicit SlideAssembler(SlideShelf& shelf) noexcept;

    /// Starts the object of a header; the same TransportId again changes
    /// nothing, another one drops the old object. Busy without a slot.
    [[nodiscard]] RadioStatus start(TransportId id, const MotHeader& header);

    /// The transmitter is on this object: another one is dropped.
    void follow(TransportId id) noexcept;

    /// Writes a body segment; one of no object or already there is
    /// ignored. BadReply when it does not fit or the whole picture is not
    /// of its format, which drops it.
    [[nodiscard]] RadioStatus add(const MscGroup& group);

    /// The picture once it is whole.
    [[nodiscard]] std::optional<SlideDraft> finished() const noexcept;

    /// Forgets the object in progress.
    void drop() noexcept;

private:
    [[nodiscard]] bool takes(const MscGroup& group) const noexcept;
    [[nodiscard]] RadioStatus write(const MscGroup& group);
    [[nodiscard]] RadioStatus checkWhole();

    SlideShelf& shelf_;
    std::optional<MotObject> object_{};
    DraftSlot draft_{};
};

}  // namespace radio
