// uses-cert: stamp-file GOLD 760C-D20C-28C7-DA05
/// @file
/// The segments of one MOT object.

#include "radio/mot_object.hpp"

namespace radio {

// uses-cert: stamp GOLD B993-1901-A5C3-B0CB
MotObject::MotObject(TransportId id, const MotHeader& header) noexcept
    : id_(id), header_(header)
{
}

// uses-cert: stamp GOLD D1F8-F40E-9A25-9B64
bool MotObject::has(SegmentNumber number) const noexcept
{
    return received_[number.value()];
}

// uses-cert: stamp GOLD 0AA3-8716-B77B-5FE8
RadioResult<core::Size<core::bytes>> MotObject::place(
    const MscGroup& group) noexcept
{
    const auto offset = group.end == SegmentEnd::Last ? lastOffset(group)
                                                      : plainOffset(group);
    if (!offset) {
        return std::unexpected(RadioError::BadReply);
    }
    note(group);
    return core::Size<core::bytes>(static_cast<std::int64_t>(*offset));
}

// uses-cert: stamp GOLD D032-6F85-323F-4699
ObjectProgress MotObject::progress() const noexcept
{
    const bool whole = layout_.last &&
                       received_.count() == *layout_.last + 1 &&
                       filled_ == bodyBytes();
    return whole ? ObjectProgress::Complete : ObjectProgress::Partial;
}

// uses-cert: stamp GOLD 1717-3B9F-7F32-9CC2
TransportId MotObject::id() const noexcept
{
    return id_;
}

// uses-cert: stamp GOLD 11A8-7671-9F70-3A5B
const MotHeader& MotObject::header() const noexcept
{
    return header_;
}

// uses-cert: stamp GOLD 8287-E12E-6644-C6A3
std::size_t MotObject::bodyBytes() const noexcept
{
    return static_cast<std::size_t>(header_.body.value());
}

// uses-cert: stamp GOLD 84AE-65A6-180A-4AED
std::optional<std::size_t> MotObject::lastOffset(
    const MscGroup& group) const noexcept
{
    const std::size_t number = group.number.value();
    const std::size_t length = group.segment.size();
    if (layout_.last || length == 0 || length > bodyBytes() ||
        (received_ >> number).any()) {
        return std::nullopt;
    }
    const std::size_t offset = bodyBytes() - length;
    if (layout_.size && offset != number * *layout_.size) {
        return std::nullopt;
    }
    return offset;
}

// uses-cert: stamp GOLD A0FE-DF79-3A6B-7B10
std::optional<std::size_t> MotObject::plainOffset(
    const MscGroup& group) const noexcept
{
    const std::size_t number = group.number.value();
    const std::size_t length = group.segment.size();
    if (length == 0 || layout_.size.value_or(length) != length ||
        (layout_.last && number > *layout_.last)) {
        return std::nullopt;
    }
    const std::size_t offset = number * length;
    if (offset + length > bodyBytes()) {
        return std::nullopt;
    }
    return offset;
}

// uses-cert: stamp GOLD 25AA-D864-9F7F-0C09
void MotObject::note(const MscGroup& group) noexcept
{
    const std::size_t number = group.number.value();
    if (group.end == SegmentEnd::Last) {
        layout_.last = number;
    } else {
        layout_.size = group.segment.size();
    }
    received_.set(number);
    filled_ += group.segment.size();
}

}  // namespace radio
