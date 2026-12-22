// uses-cert: stamp-file GOLD AB83-878A-E661-3AAA
/// @file
/// Assembly of the body of one picture.

#include "radio/slide_assembler.hpp"

#include <algorithm>

#include "radio/slide_signature.hpp"

namespace radio {

// uses-cert: stamp GOLD 36F7-A0D6-4CB8-E058
SlideAssembler::SlideAssembler(SlideShelf& shelf) noexcept : shelf_(shelf) {}

// uses-cert: stamp GOLD D016-83ED-3E13-034B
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

// uses-cert: stamp GOLD 382F-2F0C-4683-95B9
void SlideAssembler::follow(TransportId id) noexcept
{
    if (object_ && object_->id() != id) {
        drop();
    }
}

// uses-cert: stamp GOLD 0BDE-68E9-74C6-EA7E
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

// uses-cert: stamp GOLD C719-40C2-4C39-3FF3
std::optional<SlideDraft> SlideAssembler::finished() const noexcept
{
    if (!object_ || object_->progress() != ObjectProgress::Complete) {
        return std::nullopt;
    }
    const MotHeader& header = object_->header();
    return SlideDraft{draft_.slot, header.image, header.body, header.name,
                      header.trigger};
}

// uses-cert: stamp GOLD 621F-C0FE-C3A5-14C7
void SlideAssembler::drop() noexcept
{
    object_.reset();
}

// uses-cert: stamp GOLD B642-6D57-9072-38B5
bool SlideAssembler::takes(const MscGroup& group) const noexcept
{
    return object_ && !object_->has(group.number);
}

// uses-cert: stamp GOLD 354D-3D49-6EAD-38A7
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

// uses-cert: stamp GOLD CBED-279B-7458-E947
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
