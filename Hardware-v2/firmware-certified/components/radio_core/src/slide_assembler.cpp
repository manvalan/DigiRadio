// uses-cert: stamp-file GOLD 933F-3D94-2807-48DA
/// @file
/// Assembly of the body of one picture.

#include "radio/slide_assembler.hpp"

#include <algorithm>

#include "radio/slide_signature.hpp"

namespace radio {

// uses-cert: stamp GOLD 4003-5E59-7EB3-4B14
SlideAssembler::SlideAssembler(SlideShelf& shelf) noexcept : shelf_(shelf) {}

// uses-cert: stamp GOLD 09A4-3200-152E-D43A
RadioStatus SlideAssembler::start(TransportId id, const MotHeader& header)
{
    follow(id);
    if (object_) {
        return {};
    }
    const auto draft = shelf_.claimDraft();
    if (!draft || static_cast<std::size_t>(header.body.value()) >
                      draft->bytes.size()) {
        return std::unexpected(RadioError::Busy);
    }
    draft_ = *draft;
    object_.emplace(id, header);
    return {};
}

// uses-cert: stamp GOLD 0B42-57BB-1F15-E9A1
void SlideAssembler::follow(TransportId id) noexcept
{
    if (object_ && object_->id() != id) {
        drop();
    }
}

// uses-cert: stamp GOLD F592-DAF1-85AE-4805
RadioStatus SlideAssembler::add(const MscGroup& group)
{
    follow(group.id);
    if (!takes(group)) {
        return {};
    }
    const auto written = write(group);
    if (!written) {
        return written;
    }
    return checkWhole();
}

// uses-cert: stamp GOLD 9E36-CA09-AD08-63D0
std::optional<SlideDraft> SlideAssembler::finished() const noexcept
{
    if (!object_ || object_->progress() != ObjectProgress::Complete) {
        return std::nullopt;
    }
    const MotHeader& header = object_->header();
    return SlideDraft{draft_.slot, header.image, header.body, header.name,
                      header.trigger};
}

// uses-cert: stamp GOLD 106E-3A75-4959-0992
void SlideAssembler::drop() noexcept
{
    object_.reset();
}

// uses-cert: stamp GOLD DED1-6079-2EF2-3D50
bool SlideAssembler::takes(const MscGroup& group) const noexcept
{
    return object_ && !object_->has(group.number);
}

// uses-cert: stamp GOLD AC40-F1CE-A082-608E
RadioStatus SlideAssembler::write(const MscGroup& group)
{
    const auto offset = object_->place(group);
    if (!offset) {
        return std::unexpected(offset.error());
    }
    std::ranges::copy(group.segment,
                      draft_.bytes.subspan(
                          static_cast<std::size_t>(offset->value()))
                          .begin());
    return {};
}

// uses-cert: stamp GOLD EE36-9686-9C0D-7834
RadioStatus SlideAssembler::checkWhole()
{
    const auto whole = finished();
    if (!whole || signatureMatches(
                      whole->image,
                      draft_.bytes.first(static_cast<std::size_t>(
                          whole->size.value())))) {
        return {};
    }
    drop();
    return std::unexpected(RadioError::BadReply);
}

}  // namespace radio
